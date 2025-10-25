#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <calcLib.h>

int main(int argc, char *argv[])
{
  /* Initialize the library, this is needed for this library. */
  initCalcLib();
  char *ptr;
  ptr = randomType(); // Get a random arithmetic operator.

  double f1, f2, fresult;
  int i1, i2, iresult;

  i1 = randomInt();
  i2 = randomInt();
  f1 = randomFloat();
  f2 = randomFloat();

  printf("  Int Values: %d %d \n", i1, i2);
  printf("Float Values: %8.8g %8.8g \n", f1, f2);

  /* Act differently depending on what operator you got, judge type by first char in string. If 'f' then a float */
  if (ptr[0] == 'f')
  {
    if (strcmp(ptr, "fadd") == 0)
    {
      fresult = floatAdd(f1, f2);
    }
    else if (strcmp(ptr, "fsub") == 0)
    {
      fresult = floatSub(f1, f2);
    }
    else if (strcmp(ptr, "fmul") == 0)
    {
      fresult = floatMul(f1, f2);
    }
    else if (strcmp(ptr, "fdiv") == 0)
    {
      fresult = floatDiv(f1, f2);
    }
    printf("%s %8.8g %8.8g = %8.8g\n", ptr, f1, f2, fresult);
  }
  else
  {
    if (strcmp(ptr, "add") == 0)
    {
      iresult = add(i1, i2);
    }
    else if (strcmp(ptr, "sub") == 0)
    {
      iresult = sub(i1, i2);
    }
    else if (strcmp(ptr, "mul") == 0)
    {
      iresult = mul(i1, i2);
    }
    else if (strcmp(ptr, "div") == 0)
    {
      iresult = intDiv(i1, i2);
    }
    printf("%s %d %d = %d \n", ptr, i1, i2, iresult);
  }

  /* This section shows how to read a line from stdin, process and do a similar operation as above. */
  char *lineBuffer = NULL;
  size_t lenBuffer = 0;
  ssize_t nread = 0;
  printf("Print a command: ");
  nread = getline(&lineBuffer, &lenBuffer, stdin);
  if (nread == -1)
  {
    printf("getline failed.\n");
    exit(1);
  }

  printf("got:> %s \n", lineBuffer);

  int rv;
  char command[10];

  rv = sscanf(lineBuffer, "%s", command);
  if (rv == EOF)
  {
    printf("Sscanf failed.\n");
    free(lineBuffer);
    exit(1);
  }

  printf("Command: |%s|\n", command);

  if (command[0] == 'f')
  {
    printf("Float\t");
    rv = sscanf(lineBuffer, "%s %lg %lg", command, &f1, &f2);
    if (rv == EOF)
    {
      printf("Sscanf failed.\n");
      free(lineBuffer);
      exit(1);
    }
    if (strcmp(command, "fadd") == 0)
    {
      fresult = floatAdd(f1, f2);
    }
    else if (strcmp(command, "fsub") == 0)
    {
      fresult = floatSub(f1, f2);
    }
    else if (strcmp(command, "fmul") == 0)
    {
      fresult = floatMul(f1, f2);
    }
    else if (strcmp(command, "fdiv") == 0)
    {
      fresult = floatDiv(f1, f2);
    }
    printf("%s %8.8g %8.8g = %8.8g\n", command, f1, f2, fresult);
  }
  else
  {
    printf("Int\t");
    rv = sscanf(lineBuffer, "%s %d %d", command, &i1, &i2);
    if (rv == EOF)
    {
      printf("Sscanf failed.\n");
      free(lineBuffer);
      exit(1);
    }
    if (strcmp(command, "add") == 0)
    {
      iresult = add(i1, i2);
    }
    else if (strcmp(command, "sub") == 0)
    {
      iresult = sub(i1, i2);
    }
    else if (strcmp(command, "mul") == 0)
    {
      iresult = mul(i1, i2);
    }
    else if (strcmp(command, "div") == 0)
    {
      iresult = intDiv(i1, i2);
    }
    else
    {
      printf("No match\n");
    }
    printf("%s %d %d = %d \n", command, i1, i2, iresult);
  }

  free(lineBuffer);
  return 0;
}