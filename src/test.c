#include <stdio.h>
#include "game.h"
int main(void){int e=game_test();printf("Game test: %s (%d)\n",e?"FAIL":"PASS",e);return e;}
