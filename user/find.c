#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// Dosya adını path'ten ayıklayan fonksiyon
char*
fmtname(char *path)
{
  char *p;

  // Son / karakterini bul
  for(p=path+strlen(path); p >= path && *p != '/'; p--)
    ;
  p++;

  return p;
}

// Belirli bir dizinde dosya arayan recursive fonksiyon
void
find(char *path, char *filename)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  // Dosya veya dizini aç
  if((fd = open(path, 0)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  // Dosya bilgilerini al
  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  switch(st.type){
  case T_FILE:
    // Eğer dosya ise, adını kontrol et
    if(strcmp(fmtname(path), filename) == 0){
      printf("%s\n", path);
    }
    break;

  case T_DIR:
    // Eğer dizin ise, path çok uzun olmasın
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
      printf("find: path too long\n");
      break;
    }
    
    // Buffer'a path'i kopyala
    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';
    
    // Dizindeki her entry için
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inum == 0)
        continue;
      
      // "." ve ".." dizinlerini atla
      if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
        continue;
      
      // Dosya adını buffer'a ekle
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;
      
      // Dosya bilgilerini al
      if(stat(buf, &st) < 0){
        printf("find: cannot stat %s\n", buf);
        continue;
      }
      
      // Eğer dosya ise ve isim eşleşiyorsa yazdır
      if(st.type == T_FILE && strcmp(de.name, filename) == 0){
        printf("%s\n", buf);
      }
      
      // Eğer dizin ise, recursive olarak ara
      if(st.type == T_DIR){
        find(buf, filename);
      }
    }
    break;
  }
  
  close(fd);
}

int
main(int argc, char *argv[])
{
  if(argc != 3){
    fprintf(2, "Usage: find <directory> <filename>\n");
    exit(1);
  }

  find(argv[1], argv[2]);
  exit(0);
}
