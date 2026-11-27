#ifndef C_SHELL_PARSER_H
#define C_SHELL_PARSER_H

#include "base.h"

ParsedDataPtr SplitInputSection(ParsedDataPtr mypd, int SectionLen, char* Input, int StartingIndex, int mode);

ParsedDataPtr Tokenize(char* Input);

#endif
