#include "utils.h"

void intToChar(int data, char *str, int size)
{
  int i = 0;

  while (i < size)
  {
    str[i] = (data % 10) + '0';
    data = data / 10;
    i++;
  }
  // invert the string
  for (int j = 0; j < i / 2; j++)
  {
    char temp = str[j];
    str[j] = str[i - j - 1];
    str[i - j - 1] = temp;
  }
}

// create join function to join an array of char
String joinData(int vals[bufferLength], int size)
{
  String str = "";
  for (int i = 0; i < size; i++)
  {
    str += String(vals[i]) + ",";
  }
  return str;
}
