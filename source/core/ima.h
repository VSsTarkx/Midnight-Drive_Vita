/* Compression sonore IMA-ADPCM stéréo (4 bits par échantillon) : sert aux radios du jeu et aux MP3 importés.
   Un bloc = 2048 octets = 2041 trames stéréo. Fichier .gtm : en-tête de 64 octets puis les blocs. */
#pragma once
#include <stdint.h>

#define IMA_BLOCK 2048
#define IMA_FRAMES 2041
#define GTM_MAGIC 0x324D5447u      /* "GTM2" */
#define GTM_HEAD 64
#define GTM_TITLE 48

typedef struct {
    uint32_t magic, frames, rate, blocks;
    char title[GTM_TITLE];         /* nom affiché (UTF-8) */
} GtmHeader;

/* pcm : trames G,D entrelacées (frames <= IMA_FRAMES, complété si moins). idx : état d'indice (2 canaux), conservé d'un bloc à l'autre */
void ima_encode_block(const int16_t *pcm, int frames, uint8_t *blk, int idx[2]);
/* renvoie IMA_FRAMES trames stéréo entrelacées dans out */
void ima_decode_block(const uint8_t *blk, int16_t *out);
