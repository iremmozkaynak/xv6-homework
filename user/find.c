#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// Function that extracts the file name from the path
char*
fmtname(char *path)
{
  char *p;

  for(p=path+strlen(path); p >= path && *p != '/'; p--)
    ;
  p++;

  return p;
}

//Recursive function searching for a file in a specific directory
void
find(char *path, char *filename)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  // Open the file or directory
  if((fd = open(path, 0)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  // Get file information
  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  switch(st.type){
  case T_FILE:
    //If it is a file, check its name
    if(strcmp(fmtname(path), filename) == 0){
      printf("%s\n", path);
    }
    break;

  case T_DIR:
    //If it is a directory, check the path length
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
      printf("find: path too long\n");
      break;
    }
    
    // Copy the path to Buffer
    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';
    
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inum == 0)
        continue;
      
      //Skip the “.” and “..”
      if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
        continue;
      
      // Add the file name to the buffer
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;
      
      if(stat(buf, &st) < 0){
        printf("find: cannot stat %s\n", buf);
        continue;
      }
      
      //If it is a file and the name matches, print it.
      if(st.type == T_FILE && strcmp(de.name, filename) == 0){
        printf("%s\n", buf);
      }
      
      // If it is a directory, search recursively
      if(st.type == T_DIR){
        find(buf, filename);
      }
    }
    break;
  }
  
  close(fd);
}

int
//Main function
main(int argc, char *argv[])
{
  if(argc != 3){
    fprintf(2, "Usage: find <directory> <filename>\n");
    exit(1);
  }

  find(argv[1], argv[2]);
  exit(0);
}
