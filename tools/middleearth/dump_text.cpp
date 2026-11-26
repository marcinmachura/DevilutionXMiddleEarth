// Dumps the Middle-earth fork's speech table as raw TSV (index, scroll flag, fork sound value, text).
// Newlines and tabs in the text are escaped as \n and \t. See convert_text.py and regenerate.sh.
#include <cstdio>

#include "textdat.h"

using namespace devilution;

int main()
{
	for (int i = 0; i <= TEXT_BBOOKC; i++) { // the last active speech; later ones are commented out
		const Speech &s = Speeches[i];
		std::printf("%d\t%d\t%d\t", i, s.scrlltxt, (int)s.sfxnr);
		for (const char *c = s.txtstr; *c != '\0'; c++) {
			if (*c == '\n')
				std::fputs("\\n", stdout);
			else if (*c == '\t')
				std::fputs("\\t", stdout);
			else
				std::putchar(*c);
		}
		std::putchar('\n');
	}
	return 0;
}
