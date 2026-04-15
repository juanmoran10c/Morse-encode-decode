#include "morse.h"

#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

typedef struct {
  char c;
  const char *code;
} TextMorse;

//<https://en.wikipedia.org/wiki/Morse_code#/media/File:International_Morse_Code.svg>
static const TextMorse char_codes[] = {
  { 'A', ".-" },
  { 'B', "-..." },
  { 'C', "-.-." },
  { 'D', "-.." },
  { 'E', "." },
  { 'F', "..-." },
  { 'G', "--." },
  { 'H', "...." },
  { 'I', ".." },
  { 'J', ".---" },
  { 'K', "-.-" },
  { 'L', ".-.." },
  { 'M', "--" },
  { 'N', "-." },
  { 'O', "---" },
  { 'P', ".--." },
  { 'Q', "--.-" },
  { 'R', ".-." },
  { 'S', "..." },
  { 'T', "-" },
  { 'U', "..-" },
  { 'V', "...-" },
  { 'W', ".--" },
  { 'X', "-..-" },
  { 'Y', "-.--" },
  { 'Z', "--.." },

  { '1', ".----" },
  { '2', "..---" },
  { '3', "...--" },
  { '4', "....-" },
  { '5', "....." },
  { '6', "-...." },
  { '7', "--..." },
  { '8', "---.." },
  { '9', "----." },
  { '0', "-----" },

  { '\0', ".-.-." }, //AR Prosign indicating End-of-message
                     //<https://en.wikipedia.org/wiki/Prosigns_for_Morse_code>
};


/** Return NUL-terminated morse code string (like "..--") for char
 *  c. Returns NULL if there is no code for c.
 */
static const char *
char_to_morse(Byte c) {
  for (int i = 0; i < sizeof(char_codes)/sizeof(char_codes[0]); i++) {
    if (char_codes[i].c == c) return char_codes[i].code;
  }
  return NULL;
}


/** Given a NUL-terminated morse code string (like "..--") for a
    single char, return the corresponding char. Returns < 0 if code is
    invalid.
 */
static int
morse_to_char(const char *code) {
  for (int i = 0; i < sizeof(char_codes)/sizeof(char_codes[0]); i++) {
    if (strcmp(char_codes[i].code, code) == 0) return char_codes[i].c;
  }
  return -1;
}

#include "inlines.h"

/** Given an array of Bytes, a bit index is the offset of a bit
 *  in the array (with MSB having offset 0).
 *
 *  Given a bytes[] array and some bitOffset, and assuming that
 *  BITS_PER_BYTE is 8, then (bitOffset >> 3) represents the index of
 *  the byte within bytes[] and (bitOffset & 0x7) gives the bit-index
 *  within the byte (MSB represented by bit-index 0) and .
 *
 *  For example, given array a[] = {0xB1, 0xC7} which is
 *  { 0b1011_0001, 0b1100_0111 } we have the following:
 *
 *     Bit-Offset   Value
 *        0           1
 *        1           0
 *        2           1
 *        3           1
 *        4           0
 *        5           0
 *        6           0
 *        7           1
 *        8           1
 *        9           1
 *       10           0
 *       11           0
 *       12           0
 *       13           1
 *       14           1
 *       15           1
 *
 */


/** Return a mask for a Byte with the single bit at bitIndex set to 1,
 *  all other bits set to 0.  Note that bitIndex == 0 represents the
 *  MSB, bitIndex == 1 represents the next significant bit and so on.
 *
 *  For example, if bitIndex == 0, then it should return 0x80 if
 *  BITS_PER_BYTE == 8 but 0x8000 if BITS_PER_BYTE == 16.  If bitIndex
 *  == 2, then it should return 0x20 if BITS_PER_BYTE == 8 but 0x2000
 *  if BITS_PER_BYTE == 16. Note that the code should work for any
 *  value of BITS_PER_BYTE.
 */
static inline unsigned
byte_bit_mask(unsigned bitIndex)
{
  //bit twiddling
  return 1u << (BITS_PER_BYTE - 1 - bitIndex);
}

/** Given a power-of-2 powerOf2, return log2(powerOf2) */
static inline unsigned
get_log2_power_of_2(unsigned powerOf2)
{
unsigned log = 0;
unsigned i = 1;
  // use loop to count the num of log base 2 by shift operations
while (i < powerOf2) {
	i <<= 1;
	log++;
  }
	return log;
}

/** Given a bitOffset return the bitIndex part of the bitOffset. */
static inline unsigned
get_bit_index(unsigned bitOffset)
{
	return bitOffset & (BITS_PER_BYTE - 1);
}

/** Given a bitOffset return the byte offset part of the bitOffset */
static inline unsigned
get_byte_offset(unsigned bitOffset)
{
  //divide bitoffset by number of bits per byte
const unsigned shift = get_log2_power_of_2(BITS_PER_BYTE);
return bitOffset >> shift;
}

/** Return bit at offset bitOffset in array[]; i.e., return
 *  (bits(array))[bitOffset]
 */
static inline unsigned
get_bit_at_offset(const Byte array[], unsigned bitOffset)
{
//return 0 or 1 for bit at bitOffset
unsigned byteOff = get_byte_offset(bitOffset);
unsigned bitIdx = get_bit_index(bitOffset);
unsigned mask = byte_bit_mask(bitIdx);
return (array[byteOff] & mask) != 0;
}

/** Set bit selected by bitOffset in array to bit. */
static inline void
set_bit_at_offset(Byte array[], unsigned bitOffset, unsigned bit)
{
  //set the bit to 0 or 1
	unsigned byteOff = get_byte_offset(bitOffset);
	unsigned bitIdx = get_bit_index(bitOffset);
  Byte mask = (Byte) byte_bit_mask(bitIdx);
	if (bit) {
		array[byteOff] |= mask;
  }
	else {
    		array[byteOff] &= (Byte)~mask;
  }
}

/** Set count bits in array[] starting at bitOffset to bit.  Return
 *  bit-offset one beyond last bit set.
 */
static inline unsigned
set_bits_at_offset(Byte array[], unsigned bitOffset,
                   unsigned bit, unsigned count)
{
  //set count bits starting at bitOffset

  for (unsigned i = 0; i < count; i++) {
	  set_bit_at_offset(array, bitOffset + i, bit);
  }
  
  return bitOffset + count;
}

/** Return count of run of identical bits starting at bitOffset
 *  in bytes[nBytes].
 *  Returns 0 when bitOffset outside bytes[nBytes].
 */
static inline unsigned
run_length(const Byte bytes[], unsigned nBytes, unsigned bitOffset)
{
  //count how many bits are the same
	
  unsigned totalBits = nBytes * BITS_PER_BYTE;
  if (bitOffset >= totalBits) {
    return 0;
  }
	
  unsigned first = get_bit_at_offset(bytes, bitOffset);
  unsigned len = 0;

  while (bitOffset + len < totalBits) {
	  unsigned cur = get_bit_at_offset(bytes, bitOffset + len); //current check

	  if (cur != first) {
		break;
	  }
	  len++;
  }

  return len;
}



/** Convert text[nText] into a binary encoding of morse code in
 *  morse[].  It is assumed that array morse[] is initially all zero
 *  and is large enough to represent the morse code for all characters
 *  in text[].  The result in morse[] should be terminated by the
 *  morse prosign AR.  Any sequence of non-alphanumeric characters in
 *  text[] should be treated as a *single* inter-word space.  Leading
 *  non alphanumeric characters in text are ignored.
 *
 *  Returns count of number of bytes used within morse[].
 */
int
text_to_morse(const Byte text[], unsigned nText, Byte morse[])
{
unsigned textIndex = 0;
unsigned bitOffset = 0;
//skip non-alphanumeric characters
while (textIndex < nText && !isalnum((unsigned char)text[textIndex])) {
    textIndex++;  
}

// process each character in the encoding loop
while (textIndex < nText){
	Byte c = text[textIndex];
	// if a character is NOT alphanumeric
	if (!isalnum((unsigned char)c)) {
        	while (textIndex < nText && !isalnum((unsigned char)text[textIndex])) {
    			textIndex++;
  		}
		if (textIndex >= nText) {
    			break;  // exit main while loop, then append AR
		}
		bitOffset = set_bits_at_offset(morse,bitOffset,0,4);
		continue; // keep going to not re-read reference
	}

	// encode 1 alphanumeric char
	if (c >= 'a' && c <= 'z') c = (Byte)(c - 'a' + 'A');  // to uppercase
	const char *code = char_to_morse(c);
	if (code == NULL) return -1;
	//write dot and dash bits for their offset
	for (unsigned i = 0; code[i] != '\0'; i++) {
      		if (code[i] == '.') {
        		bitOffset = set_bits_at_offset(morse, bitOffset, 1, 1);
        		bitOffset = set_bits_at_offset(morse, bitOffset, 0, 1);
      		}
      		else { // '-'
        		bitOffset = set_bits_at_offset(morse, bitOffset, 1, 3);
       	 		bitOffset = set_bits_at_offset(morse, bitOffset, 0, 1);
      		}
    	}
	bitOffset = set_bits_at_offset(morse, bitOffset, 0, 2); // add 2 more zeros to make 3
	textIndex++; // move to next input
}
const char *code = char_to_morse('\0');
if (code == NULL) return -1;
unsigned codeIndex = 0;
//Append AR terminator
while (code[codeIndex] != '\0') {
	if (code[codeIndex] == '.') {
		bitOffset = set_bits_at_offset(morse, bitOffset, 1, 1);
    		bitOffset = set_bits_at_offset(morse, bitOffset, 0, 1);
	}
	else {
		bitOffset = set_bits_at_offset(morse, bitOffset, 1, 3);
    		bitOffset = set_bits_at_offset(morse, bitOffset, 0, 1);
	}

	codeIndex++;
}
//finish AR char
bitOffset = set_bits_at_offset(morse, bitOffset, 0, 2);
// return the bytes used
unsigned numBytesUsed = (bitOffset + BITS_PER_BYTE - 1) / BITS_PER_BYTE;
return numBytesUsed;
}



/** Convert AR-prosign terminated binary Morse encoding in
 *  morse[nMorse] into text in text[].  It is assumed that array
 *  text[] is large enough to represent the decoding of the code in
 *  morse[].  Leading zero bits in morse[] are ignored.  Encodings
 *  representing word separators are output as a space ' ' character.
 *
 *  Returns count of number of bytes used within text[], < 0 on error.
 */
int
morse_to_text(const Byte morse[], unsigned nMorse, Byte text[])
{
  //decode bits from morse[] into characters in text[] and return num of bytes used
unsigned bitOffset = 0; //curent pos in bitstream
unsigned totalBits = nMorse * BITS_PER_BYTE;
unsigned textIndex = 0;  //next decoded character write 

char code[8]; //stores dots and dashes for 1 character
unsigned codeLen = 0;

// skip leading zeros . increment
while (bitOffset < totalBits && get_bit_at_offset(morse, bitOffset) == 0) {
    bitOffset++;
  }

//decoding loop for all bits
while (bitOffset < totalBits) {

    // current bit is a dot or a dash
	if (get_bit_at_offset(morse, bitOffset) == 1) {

		unsigned ones = run_length(morse, nMorse, bitOffset);

		if (ones == 1) {
			code[codeLen++] = '.';
		}
		else if (ones == 3) {
			code[codeLen++] = '-';
		}
		else {
			return -1; // invalid length
		}
		//increment to next
		bitOffset += ones;
		continue;
	}
	//current bit is silence
	unsigned zeros = run_length(morse, nMorse, bitOffset);
	// between characters
	if (zeros == 1) {
		bitOffset += 1;
		continue;
	}
	if (zeros >= 3) {
      // finish current character if exists
      		if (codeLen > 0) {
        		code[codeLen] = '\0';

        		int ch = morse_to_char(code);

        		if (ch < 0) {
          			return -1;
        		}

        		// AR indicating end of message
        		if (ch == '\0') {
          			return textIndex;
        		}

        		text[textIndex++] = (Byte) ch;

        		codeLen = 0;
      		}
		// 7 zeros indictes a word gap, add a space
		if (zeros >= 7) {
			text[textIndex++] = (Byte) ' ';

		}

	bitOffset += zeros;

	continue;
	}
	//return for invalid lengths
	return -1;

 
}
// return for invalid val
return -1;
}
