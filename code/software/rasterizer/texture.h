#ifndef TEXTURE_H
#define TEXTURE_H
#include "psr.h"

#define SB_MAX_TEXTURES 1024
extern "C" void ColorByteSwap(unsigned char* color);

// rgba texture
class Texture
{
public:

	enum ResizeMode
	{
		RESIZE_NO,
		RESIZE_STRETCH,
		RESIZE_FILL
	};
	Texture();
	~Texture();
	/* 
	 * allocate memory for texture, copy data from (*data) ( if it not null ),
	 * resize to upper POT size, build lods.
	*/

	void Convert2GRBS(SBint texture_id); // unused
	void FindAndReplaceColor(SBint texture_id, const unsigned char *color_key,
		const unsigned char *new_color); // unused
	void SwapRedBlueChannles(SBint texture_id); // unused

	SBint Create(SBint Width, SBint Height, const SBubyte* pPalette, const SBubyte* pSource,
		ResizeMode ResizeMode = RESIZE_STRETCH, SBboolean BuildPaletteLods = false);
	SBvoid Delete(SBint texture_id);
	SBint SizeX(SBint texture_id) const;
	SBint SizeY(SBint texture_id) const;
	SBint OriginalSizeX(SBint texture_id) const;
	SBint OriginalSizeY(SBint texture_id) const;
	SBint SizeXLog2(SBint texture_id) const;
	SBint SizeYLog2(SBint texture_id) const;
	SBint MaxLod(SBint texture_id) const;

	const SBubyte* GetData(SBint texture_id) const;
	const SBubyte* GetLodData(SBint texture_id, SBint lod) const;
	const SBubyte* GetPalette(SBint texture_id) const;
	SBboolean IsColorMappedImage(SBint texture_id) const;

	SBvoid ConvertFromIndexedToRGBA(SBint texture_id);
	SBvoid SetColorKeyToAlpha(SBint texture_id, const SBubyte* color_key,
		SBubyte alpha);			// work only for RGBA textures

private:

	static void RGB2RGBS(int sx, int sy, unsigned char *in_out_data); // called by Convert2GRBS, Convert2GRBS is unused

	SBubyte FindNearestColorInPalette(SBint texture_id, const SBubyte* color);
	SBvoid ResizeToNearestPOTCeil(SBint texture_id, const SBubyte* pSource, SBint Width, SBint Height,
		SBboolean IndexedImage, Texture::ResizeMode ResizeMode, SBvoid** ppVoidBuffer);
	// Generate lod for palettized texture. Method is slow, and alpha of lods undefined.
	SBvoid GenLodPalettized(SBint texture_id, SBint sx, SBint sy, const SBubyte* in_data, SBubyte* out_data);
	SBvoid GenLod(SBint texture_id, SBint sx, SBint sy, const SBubyte* in_data, SBubyte* out_data);


	typedef struct
	{
		unsigned char* data;
		unsigned char* lods_data[PSR_MAX_TEXTURE_SIZE_LOG2];
		unsigned char* palette;
		int original_size_x, original_size_y;
		//size = 2^ceil( log2(original_size) )
		int size_x, size_y;
		int size_x_log2, size_y_log2;
		int max_lod;
		bool IsColorMapped;
	} SBtexture;

	SBuint texture_count;
	SBint texture_id;
	SBtexture texture[SB_MAX_TEXTURES];
};

extern Texture g_texture;

#endif // TEXTURE_H