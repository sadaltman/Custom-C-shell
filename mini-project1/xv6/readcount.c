  //LLM GENERATED CODE BEGINS

#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int
main(void)
{
  int initial_count, final_count;
  char buf[100];
  int fd;

  // 1. Get initial read count
  initial_count = getreadcount();
  printf("Initial read count: %d\n", initial_count);

  // 2. Read 100 bytes from a file
  // Create a dummy file to read from
  fd = open("dummy.txt", O_CREATE | O_WRONLY);
  if (fd < 0)
  {
    printf("readcount: failed to create dummy.txt\n");
    exit(1);
  }
  write(fd, "a", 150); // Write more than 100 bytes to ensure read succeeds
  close(fd);

  // Open for reading
  fd = open("dummy.txt", O_RDONLY);
  if (fd < 0)
  {
    printf("readcount: failed to open dummy.txt for reading\n");
    exit(1);
  }

  int bytes_read = read(fd, buf, 100);
  if (bytes_read < 0)
  {
    printf("readcount: read failed\n");
    exit(1);
  }
  printf("Read %d bytes from dummy.txt\n", bytes_read);
  close(fd);
  unlink("dummy.txt"); // Clean up the dummy file

  // 3. Get final read count and verify
  final_count = getreadcount();
  printf("Final read count: %d\n", final_count);
  printf("Difference: %d\n", final_count - initial_count);

  if (final_count - initial_count == bytes_read)
  {
    printf("Test PASSED!\n");
  }
  else
  {
    printf("Test FAILED!\n");
  }

  exit(0);
}

  //LLM GENERATED CODE BEGINS
