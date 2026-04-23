
#ifndef SRC_HPP
#define SRC_HPP

#include <vector>
#include <list>

/**
 * Get specified 4096 * n bytes from the memory.
 * @param n
 * @return the address of the block
 */
int* getNewBlock(int n);

/**
 * Free specified 4096 * n bytes from the memory.
 * @param block the pointer to the block
 * @param n
 */
void freeBlock(const int* block, int n);

class Allocator {
private:
    struct BlockInfo {
        int* block;
        int blockSize;  // in number of 4096-byte blocks
        int* currentPos;
        int remainingSpace;  // in number of ints
        
        BlockInfo(int* ptr, int size) : block(ptr), blockSize(size), currentPos(ptr), 
                                       remainingSpace(size * 4096 / sizeof(int)) {}
    };
    
    struct FreeChunk {
        int* pointer;
        int size;  // in number of ints
        
        FreeChunk(int* ptr, int s) : pointer(ptr), size(s) {}
    };
    
    std::vector<BlockInfo> blocks;
    std::list<FreeChunk> freeChunks;
    
    // Find a suitable free chunk
    int* findFreeChunk(int n) {
        for (auto it = freeChunks.begin(); it != freeChunks.end(); ++it) {
            if (it->size >= n) {
                int* ptr = it->pointer;
                if (it->size > n) {
                    // Split the chunk if it's larger than needed
                    it->pointer += n;
                    it->size -= n;
                } else {
                    // Remove the chunk if it's exactly the right size
                    freeChunks.erase(it);
                }
                return ptr;
            }
        }
        return nullptr;
    }
    
    // Try to allocate from current block
    int* allocateFromCurrentBlock(int n) {
        if (!blocks.empty()) {
            BlockInfo& currentBlock = blocks.back();
            if (currentBlock.remainingSpace >= n) {
                int* ptr = currentBlock.currentPos;
                currentBlock.currentPos += n;
                currentBlock.remainingSpace -= n;
                return ptr;
            }
        }
        return nullptr;
    }
    
    // Allocate a new block
    int* allocateNewBlock(int n) {
        // Calculate how many 4096-byte blocks we need
        int bytesNeeded = n * sizeof(int);
        int blocksNeeded = (bytesNeeded + 4095) / 4096;  // ceiling division
        
        int* newBlock = getNewBlock(blocksNeeded);
        if (!newBlock) return nullptr;
        
        blocks.emplace_back(newBlock, blocksNeeded);
        BlockInfo& currentBlock = blocks.back();
        
        // Allocate from the new block
        int* ptr = currentBlock.currentPos;
        currentBlock.currentPos += n;
        currentBlock.remainingSpace -= n;
        
        return ptr;
    }

public:
    Allocator() {
        // Constructor - no pre-allocation allowed
    }
    
    ~Allocator() {
        // Destructor - free all blocks
        for (auto& blockInfo : blocks) {
            freeBlock(blockInfo.block, blockInfo.blockSize);
        }
        blocks.clear();
        freeChunks.clear();
    }
    
    /**
     * Allocate a sequence of memory space of n int.
     * @param n
     * @return the pointer to the allocated memory space
     */
    int* allocate(int n) {
        if (n <= 0) return nullptr;
        
        // First try to find a suitable free chunk
        int* ptr = findFreeChunk(n);
        if (ptr) return ptr;
        
        // Then try to allocate from current block
        ptr = allocateFromCurrentBlock(n);
        if (ptr) return ptr;
        
        // Finally, allocate a new block
        return allocateNewBlock(n);
    }
    
    /**
     * Deallocate the memory that is allocated by the allocate member
     * function. If n is not the number that is called when allocating,
     * the behaviour is undefined.
     */
    void deallocate(int* pointer, int n) {
        if (!pointer || n <= 0) return;
        
        // Add the chunk to the free list
        freeChunks.emplace_back(pointer, n);
        
        // Try to merge with adjacent chunks
        for (auto it = freeChunks.begin(); it != freeChunks.end(); ++it) {
            auto nextIt = std::next(it);
            if (nextIt != freeChunks.end()) {
                // Check if current chunk and next chunk are adjacent
                if (it->pointer + it->size == nextIt->pointer) {
                    // Merge them
                    it->size += nextIt->size;
                    freeChunks.erase(nextIt);
                    nextIt = std::next(it);
                }
            }
        }
    }
};

#endif // SRC_HPP
