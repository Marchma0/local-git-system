#ifndef HASH_H
#define HASH_H

//Fonctions
int hashFile(char* source, char* dest);
char* sha256file(char* file);
char* sha256string(const char* str);

#endif
