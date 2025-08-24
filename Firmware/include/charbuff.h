#pragma once
#ifndef CHARBUFF_H_
#define CHARBUFF_H_

#include <Arduino.h>

#define MAX_PARSED_SPLIT 20
#define MAX_CHARBUFF_SIZE 2048

int split(
  char *str,
  const char* delimiter,
  char *parsed[MAX_PARSED_SPLIT]
);

int chrRemove (
  const char *str,
  size_t strSize,
  char *output,
  size_t outputSize,
  const char removable
);

int chrReplace (
  const char *str,
  size_t strSize,
  char *output,
  size_t outputSize,
  const char removable,
  const char subs
);

int safe_strlen(const char *str, size_t strSize);
int nullTerminated (const char *str, size_t strSize);
int ensureNullTerminated (char *str, size_t strLen, size_t strSize);

#endif // CHARBUFF_H_