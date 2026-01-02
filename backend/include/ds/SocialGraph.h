#pragma once

#include <fstream>
#include <cstring>

using namespace std;

// Custom dynamic array for adjacency lists
struct EdgeList {
    int* edges;
    int capacity;
    int size;

    EdgeList() : capacity(10), size(0) {
        edges = new int[capacity];
    }

    ~EdgeList() {
        delete[] edges;
    }

    void add(int userId) {
        if (size >= capacity) {
            int* newEdges = new int[capacity * 2];
            memcpy(newEdges, edges, size * sizeof(int));
            delete[] edges;
            edges = newEdges;
            capacity *= 2;
        }
        edges[size++] = userId;
    }

    bool contains(int userId) {
        for (int i = 0; i < size; i++) {
            if (edges[i] == userId) return true;
        }
        return false;
    }

    bool remove(int userId) {
        for (int i = 0; i < size; i++) {
            if (edges[i] == userId) {
                edges[i] = edges[size - 1];
                size--;
                return true;
            }
        }
        return false;
    }

    int getAt(int index) const {
        return (index >= 0 && index < size) ? edges[index] : -1;
    }

    int getSize() const {
        return size;
    }
};

// User node in adjacency list
struct UserNode {
    int userId;
    EdgeList following;
    UserNode* next;

    UserNode(int id) : userId(id), next(nullptr) {}

    ~UserNode() {
        // EdgeList destructor called automatically
    }
};

// Social Graph using custom Adjacency List for directed follows
class SocialGraph {
private:
    UserNode* head; // Linked list of users
    string filename;
    int userCount;

    struct GraphHeader {
        int totalUsers;
        int totalConnections;
    };

    UserNode* findUserNode(int userId) {
        UserNode* current = head;
        while (current != nullptr) {
            if (current->userId == userId) {
                return current;
            }
            current = current->next;
        }
        return nullptr;
    }

    UserNode* createUserNode(int userId) {
        UserNode* newNode = new UserNode(userId);
        if (head == nullptr) {
            head = newNode;
        } else {
            UserNode* current = head;
            while (current->next != nullptr) {
                current = current->next;
            }
            current->next = newNode;
        }
        userCount++;
        return newNode;
    }

public:
    SocialGraph(const string& file) : head(nullptr), filename(file), userCount(0) {
        loadFromDisk();
    }

    ~SocialGraph() {
        saveToDisk();
        // Clean up linked list
        UserNode* current = head;
        while (current != nullptr) {
            UserNode* temp = current;
            current = current->next;
            delete temp;
        }
    }

    // Follow a user (directed edge: follower -> target)
    bool followUser(int followerId, int targetId) {
        if (followerId == targetId) return false; // Can't follow yourself

        // Get or create follower node
        UserNode* followerNode = findUserNode(followerId);
        if (followerNode == nullptr) {
            followerNode = createUserNode(followerId);
        }

        // Check if already following
        if (followerNode->following.contains(targetId)) {
            return false; // Already following
        }

        followerNode->following.add(targetId);
        saveToDisk();
        return true;
    }

    // Unfollow a user
    bool unfollowUser(int followerId, int targetId) {
        UserNode* followerNode = findUserNode(followerId);
        if (followerNode == nullptr) return false;

        bool result = followerNode->following.remove(targetId);
        if (result) {
            saveToDisk();
        }
        return result;
    }

    // Get list of users that this user follows (dynamic array as simple vector)
    int* getFollowing(int userId, int& outCount) {
        UserNode* userNode = findUserNode(userId);
        if (userNode == nullptr) {
            outCount = 0;
            return nullptr;
        }

        int size = userNode->following.getSize();
        outCount = size;
        
        if (size == 0) return nullptr;

        int* result = new int[size];
        for (int i = 0; i < size; i++) {
            result[i] = userNode->following.getAt(i);
        }
        return result;
    }

    // Get list of users that follow this user
    int* getFollowers(int userId, int& outCount) {
        int* followers = new int[10]; // Start with capacity of 10
        int capacity = 10;
        int count = 0;

        UserNode* current = head;
        while (current != nullptr) {
            if (current->following.contains(userId)) {
                if (count >= capacity) {
                    int* newFollowers = new int[capacity * 2];
                    memcpy(newFollowers, followers, count * sizeof(int));
                    delete[] followers;
                    followers = newFollowers;
                    capacity *= 2;
                }
                followers[count++] = current->userId;
            }
            current = current->next;
        }

        outCount = count;
        return followers;
    }

    // Check if follower follows target
    bool isFollowing(int followerId, int targetId) {
        UserNode* followerNode = findUserNode(followerId);
        if (followerNode == nullptr) return false;
        return followerNode->following.contains(targetId);
    }

    // Get counts
    int getFollowingCount(int userId) {
        UserNode* userNode = findUserNode(userId);
        return (userNode != nullptr) ? userNode->following.getSize() : 0;
    }

    int getFollowersCount(int userId) {
        int count = 0;
        UserNode* current = head;
        while (current != nullptr) {
            if (current->following.contains(userId)) {
                count++;
            }
            current = current->next;
        }
        return count;
    }

    // Persistence
    void saveToDisk() {
        ofstream file(filename, ios::binary);
        if (!file.is_open()) return;

        // Count total connections
        int totalConnections = 0;
        UserNode* current = head;
        while (current != nullptr) {
            totalConnections += current->following.getSize();
            current = current->next;
        }

        // Write header
        GraphHeader header;
        header.totalUsers = userCount;
        header.totalConnections = totalConnections;
        file.write(reinterpret_cast<char*>(&header), sizeof(GraphHeader));

        // Write each user's following list
        current = head;
        while (current != nullptr) {
            int userId = current->userId;
            int followingCount = current->following.getSize();

            file.write(reinterpret_cast<const char*>(&userId), sizeof(int));
            file.write(reinterpret_cast<const char*>(&followingCount), sizeof(int));

            for (int i = 0; i < followingCount; i++) {
                int followedId = current->following.getAt(i);
                file.write(reinterpret_cast<const char*>(&followedId), sizeof(int));
            }

            current = current->next;
        }

        file.close();
    }

    void loadFromDisk() {
        ifstream file(filename, ios::binary);
        if (!file.is_open()) return; // File doesn't exist yet

        GraphHeader header;
        file.read(reinterpret_cast<char*>(&header), sizeof(GraphHeader));

        // Clear existing data
        UserNode* current = head;
        while (current != nullptr) {
            UserNode* temp = current;
            current = current->next;
            delete temp;
        }
        head = nullptr;
        userCount = 0;

        for (int i = 0; i < header.totalUsers; i++) {
            int userId, followingCount;
            file.read(reinterpret_cast<char*>(&userId), sizeof(int));
            file.read(reinterpret_cast<char*>(&followingCount), sizeof(int));

            UserNode* userNode = createUserNode(userId);
            for (int j = 0; j < followingCount; j++) {
                int followedId;
                file.read(reinterpret_cast<char*>(&followedId), sizeof(int));
                userNode->following.add(followedId);
            }
        }

        file.close();
    }
};
