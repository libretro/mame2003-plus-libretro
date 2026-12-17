#ifndef IGS036CRYPT_H
#define IGS036CRYPT_H

UINT16 igs036_decrypt(const UINT8 *key, UINT16 cipherword, int word_address);
void igs036_decrypt_rom32(const UINT8 *key, data32_t *rom, int bytes, int word_offset);

#endif
