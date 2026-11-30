/*
 * coffstatics [-scopetables] IN OUT
 *
 * Copies a COFF object file and turns its static (file-local) function symbols into external ones.
 * The code is not changed. LINK then lists these functions as publics in the PDB, so reccmp can
 * name them and pair them with the original's copies (CRT helpers such as qsort's shortsort).
 * With -scopetables, the compiler's static $T data symbols (the SEH scope tables the functions
 * push) become external too.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long ReadU32(const unsigned char* p)
{
	return p[0] | (p[1] << 8) | ((unsigned long) p[2] << 16) | ((unsigned long) p[3] << 24);
}

static unsigned int ReadU16(const unsigned char* p)
{
	return p[0] | (p[1] << 8);
}

int main(int argc, char** argv)
{
	FILE* f;
	unsigned char* data;
	long size;
	unsigned long symtab, count, i;
	int patched = 0;
	int scopeTables = 0;

	if (argc == 4 && strcmp(argv[1], "-scopetables") == 0) {
		scopeTables = 1;
		argv++;
		argc--;
	}
	if (argc != 3) {
		fprintf(stderr, "usage: coffstatics [-scopetables] IN OUT\n");
		return 2;
	}

	f = fopen(argv[1], "rb");
	if (!f) {
		perror(argv[1]);
		return 1;
	}
	fseek(f, 0, SEEK_END);
	size = ftell(f);
	fseek(f, 0, SEEK_SET);
	data = (unsigned char*) malloc(size);
	if (!data || fread(data, 1, size, f) != (size_t) size) {
		fprintf(stderr, "coffstatics: cannot read %s\n", argv[1]);
		return 1;
	}
	fclose(f);

	symtab = ReadU32(data + 8);
	count = ReadU32(data + 12);
	if (symtab + count * 18 > (unsigned long) size) {
		fprintf(stderr, "coffstatics: %s is not a COFF object\n", argv[1]);
		return 1;
	}

	for (i = 0; i < count; i++) {
		unsigned char* sym = data + symtab + i * 18;
		int section = (short) ReadU16(sym + 12);
		unsigned int type = ReadU16(sym + 14);

		/* Static (3) function (type 0x20) defined in one of this object's sections, or a $T scope table. */
		if (sym[16] == 3 && section > 0 &&
			(type == 0x20 || (scopeTables && type == 0 && sym[0] == '$' && sym[1] == 'T'))) {
			sym[16] = 2;
			patched++;
		}
		i += sym[17];
	}

	f = fopen(argv[2], "wb");
	if (!f || fwrite(data, 1, size, f) != (size_t) size) {
		fprintf(stderr, "coffstatics: cannot write %s\n", argv[2]);
		return 1;
	}
	fclose(f);
	printf("coffstatics: %s: %d static symbols made external\n", argv[1], patched);
	return 0;
}
