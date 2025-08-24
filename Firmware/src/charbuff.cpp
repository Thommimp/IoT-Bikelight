
#include <Arduino.h>
#include "charbuff.h"

int split(
  char *str,
  const char* delimiter,
  char *parsed[MAX_PARSED_SPLIT]
)
{
	uint8_t counter = 0;
	char *token;

	for (
    // The initial token requires the string pointer to slash.
    token = strtok(str, delimiter);
    // Either the next token is NULL, which means no more tokens (empty)
    // or we have slashed too many times, it is enough.
		(token != NULL) && (counter < MAX_PARSED_SPLIT);
    // The next token, maintains the old pointer or slashed string.
		token = strtok(NULL, delimiter)
  )
	{
		parsed[counter] = token;
		counter++;
	}
	return counter;
}

int chrReplace (
  const char *str,
  size_t strSize,
  char *output,
  size_t outputSize,
  const char removable,
  const char subs
) {
  int strLen = safe_strlen (str, strSize);
  if (!str || !output || strLen < 0) return -1;
  if (!nullTerminated(str, strSize)) return -1;
  if (outputSize < strLen + 1) return -1;

  strncpy(output, str, strLen + 1);  

  for (int i = 0 ; i < strLen + 1; i++)
  { 
    if (str[i] == removable)
      output[i] = subs;
  }

  return strLen;
}

int chrRemove (
  const char *str,
  size_t strSize,
  char *output,
  size_t outputSize,
  const char removable
) {
  // Validate input/output pointers and buffer size
  if ( !output || !str ) return -1;

  size_t strLen = safe_strlen(str, strSize);

  int cleanStringLength = 0;

  for (
    int i = 0 ;
    i < strLen && cleanStringLength < (int)(outputSize - 1);
    i++
  ) {
    if (str[i] == removable) continue;
    output[cleanStringLength++] = str[i];
  }
  
  if (cleanStringLength >= (int)outputSize) return -1;  // can't null-terminate
  
  output[cleanStringLength++] = '\0';
  return cleanStringLength;
}

int safe_strlen(const char *str, size_t strSize) {
  if (str == NULL || strSize == 0 || strSize > MAX_CHARBUFF_SIZE)
    return -1;
  for (size_t i = 0; i < strSize; ++i) {
    if (str[i] == '\0')
      return (int)i;
  }
  return -1; 
}

int nullTerminated (const char *str, size_t strSize) {
  if (strSize > MAX_CHARBUFF_SIZE) return 0;
  if (str == NULL || strSize == 0)
    return 0;

  int len = safe_strlen(str, strSize);

  if (len < 0 || len == strSize) return 0;
  return 1;
}

int ensureNullTerminated(char *str, size_t strLen, size_t strSize) {
  if (!str || strLen >= strSize) return -1;
  if (str[strLen] != '\0') str[strLen++] = '\0';
  return strLen;
}
