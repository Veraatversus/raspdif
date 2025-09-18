#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "log.h"
#include "mailbox.h"
#include "memory.h"

#define TAG "Memory"

/**
  @brief  Map physical memory located at offset into the virtual memory space

  @param  offset Offset in physical memory
  @param  length Length of memory to map
  @retval void* - Address of mapped memory in virtual space
*/
void* memory_map_physical(off_t offset, size_t length)
{
  int32_t file = open("/dev/mem", O_RDWR | O_SYNC);
  if (file == -1)
  {
    LOGF(TAG, "Failed to open /dev/mem. Error: %s", strerror(errno));
    return NULL;
  }

  // Ensure mapping is aligned to page size: mmap requires the offset to be a multiple of the page size.
  long page_size = sysconf(_SC_PAGE_SIZE);
  if (page_size <= 0)
    page_size = 4096;

  off_t aligned_offset = offset & ~(page_size - 1);
  off_t offset_delta = offset - aligned_offset;
  size_t mapped_length = length + (size_t)offset_delta;

  LOGD(TAG, "Request map offset=0x%lX length=%zu -> aligned_offset=0x%lX mapped_length=%zu page_size=%ld",
       (unsigned long)offset, length, (unsigned long)aligned_offset, mapped_length, page_size);

  // Map the physical memory (via /dev/mem) located at aligned_offset into our virtual memory
  void* mapped = mmap(NULL, mapped_length, PROT_READ | PROT_WRITE, MAP_SHARED, file, aligned_offset);
  if (mapped == MAP_FAILED)
  {
    LOGF(TAG, "Failed to map physical address 0x%lX of length %zu (aligned 0x%lX/%zu). Error: %s",
         (unsigned long)offset, length, (unsigned long)aligned_offset, mapped_length, strerror(errno));
    close(file);
    return NULL;
  }

  // Return pointer adjusted to requested offset
  void* virtual = (void*)((uintptr_t)mapped + offset_delta);

  int32_t result = close(file);
  if (result == -1)
    LOGE(TAG, "Failed to close /dev/mem. Error: %s", strerror(errno));

  LOGD(TAG, "Mapped physical address 0x%lX (aligned 0x%lX) to virtual address %p (requested %p) length %zu",
       (unsigned long)offset, (unsigned long)aligned_offset, mapped, virtual, length);

  return virtual;
}

/**
  @brief  Allocate virtual memory via mmap

  @param  length Length of memory too allocate
  @retval void* - Address of allocated memory in virtual space
*/
void* memory_allocate_virtual(size_t length)
{
  // Allocate a block of virtual memory
  void* virtual = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS | MAP_LOCKED | MAP_NORESERVE, -1, 0);
  if (virtual == MAP_FAILED)
  {
    LOGE(TAG, "Failed to allocate virtual memory of length %d. Error: %s", length, strerror(errno));
    return NULL;
  }

  LOGD(TAG, "Allocated virtual memory at 0x%X of length %d.", virtual, length);

  return virtual;
}

/**
  @brief  Allocate & lock physical memory via the VideoCore

  @param  length Length of memory too allocate
  @retval memory_physical_t - Mailbox handle and bus address
*/
memory_physical_t memory_allocate_physical(size_t length)
{
  memory_physical_t memory = {
    .handle = -1,
    .address = PTR32_NULL,
  };

  // Attempt to allocate memory from the VC
  memory.handle = mailbox_allocate_memory(length, sysconf(_SC_PAGE_SIZE), MAILBOX_MEM_FLAG_DIRECT | MAILBOX_MEM_FLAG_ZERO_INIT);
  if (memory.handle < 0)
  {
    LOGE(TAG, "Failed to allocate memory of length %d via mailbox.", length);
    return memory;
  }

  // Lock the memory to get an address
  memory.address = mailbox_lock_memory(memory.handle);
  if (memory.address == PTR32_NULL)
  {
    LOGE(TAG, "Failed to lock memory via mailbox.", length);
    return memory;
  }

  LOGD(TAG, "Allocated memory at 0x%X of length %d.", memory.address, length);

  return memory;
}

/**
  @brief  Release physical memory allocated from the VideoCore

  @param  memory Memory struct of previously allocated physical memory
  @retval int32_t - Result of mailbox calls. 0 - success
*/
int32_t memory_release_physical(const memory_physical_t* memory)
{
  int32_t result = mailbox_unlock_memory(memory->handle);
  if (result < 0)
  {
    LOGE(TAG, "Failed to unlock memory via mailbox.");
    return result;
  }

  result = mailbox_release_memory(memory->handle);
  if (result < 0)
  {
    LOGE(TAG, "Failed to release memory via mailbox.");
    return result;
  }

  return 0;
}
