#include <stdlib.h>
#include <stdio.h>
#include "texture.h"
#include "fast_math.h"

extern "C" void ColorByteSwap(SBubyte* color)
{
	SBubyte tmp = color[0];
	color[0] = color[2];
	color[2] = tmp;
}

Texture g_texture;

Texture::Texture()
{
	for (size_t i = 0; i < SB_MAX_TEXTURES; i++)
	{
		texture[i].size_x = 0;
		texture[i].size_y = 0;
		texture[i].size_x_log2 = -1;
		texture[i].size_y_log2 = -1;
		texture[i].original_size_x = 0;
		texture[i].original_size_y = 0;
		texture[i].max_lod = -1;
		texture[i].data = NULL;
		texture[i].palette = NULL;
		texture[i].IsColorMapped = false;
		memset(texture[i].lods_data, 0, sizeof(texture[i].lods_data));
	}
}

Texture::~Texture()
{
	for (size_t i = 0; i < SB_MAX_TEXTURES; i++)
	{
		for (int j = 1; j < PSR_MAX_TEXTURE_SIZE_LOG2; j++)
		{
			if (texture[i].lods_data[j] != NULL) {
				delete[] texture[i].lods_data[j];
				texture[i].lods_data[j] = NULL;
			}
		}
		if (texture[i].palette != NULL) {
			delete[] texture[i].palette;
			texture[i].palette = NULL;
		}
		if (texture[i].data != NULL) {
			delete[] texture[i].data;
			texture[i].data = NULL;
		}
	}
}

SBint
Texture::Create(SBint Width, SBint Height, const SBubyte *pPalette,
	const SBubyte *pSource, ResizeMode ResizeMode, SBboolean BuildPaletteLods)
{
	if (texture_count >= SB_MAX_TEXTURES) {
		return 0;
	}

	texture_id = 0;
	while (texture_id < texture_count &&
		texture[texture_id].data) {
		texture_id++;
	}

	texture[texture_id].original_size_x = Width;
	texture[texture_id].original_size_y = Height;
	texture[texture_id].IsColorMapped = pPalette != NULL;

	if (ResizeMode != RESIZE_NO) {
		ResizeToNearestPOTCeil(texture_id, pSource, Width, Height,
			texture[texture_id].IsColorMapped, ResizeMode,
			(void**)&texture[texture_id].data);			// resize and allocate memory
	} else {
		texture[texture_id].size_x = Width;
		texture[texture_id].size_y = Height;
		texture[texture_id].size_x_log2 = Log2Ceil(texture[texture_id].size_x);
		texture[texture_id].size_y_log2 = Log2Ceil(texture[texture_id].size_y);
		if ((1 << texture[texture_id].size_x_log2) > texture[texture_id].size_x) {
			texture[texture_id].size_x_log2--;
		}
		if ((1 << texture[texture_id].size_y_log2) > texture[texture_id].size_y) {
			texture[texture_id].size_y_log2--;
		}

		if (texture[texture_id].data != NULL) {
			delete[] texture[texture_id].data;
		}
		int data_size = Width * Height;
		if (!texture[texture_id].IsColorMapped) {
			data_size <<= 2;
		}
		texture[texture_id].data = new unsigned char[data_size];
		memcpy(texture[texture_id].data, pSource, data_size);
	}

	if (texture[texture_id].IsColorMapped) {
		texture[texture_id].palette = new unsigned char[4 * 256];
		memcpy(texture[texture_id].palette, pPalette, 4 * 256);
	}

	texture[texture_id].lods_data[0] = texture[texture_id].data;
	for (int i = 1; i < texture[texture_id].size_x_log2 &&
		i < texture[texture_id].size_y_log2; i++)
	{
		int sx = texture[texture_id].size_x >> i;
		int sy = texture[texture_id].size_y >> i;
		if (texture[texture_id].IsColorMapped) {
			if (texture[texture_id].lods_data[i] != NULL) {
				delete[] texture[texture_id].lods_data[i];
			}
			texture[texture_id].lods_data[i] = new unsigned char[sx * sy];
			if (pSource != NULL) {
				if (BuildPaletteLods) {
					GenLodPalettized(texture_id, sx << 1, sy << 1,
						texture[texture_id].lods_data[i - 1],
						texture[texture_id].lods_data[i]);
				}
			}
		} else {
			if (texture[texture_id].lods_data[i] != NULL) {
				delete[] texture[texture_id].lods_data[i];
			}
			texture[texture_id].lods_data[i] = new unsigned char[sx * sy * 4];
			if (pSource != NULL) {
				GenLod(texture_id, sx << 1, sy << 1,
					texture[texture_id].lods_data[i - 1],
					texture[texture_id].lods_data[i]);
			}
		}
	}
	texture[texture_id].max_lod = FastIntMin(texture[texture_id].size_x_log2,
		texture[texture_id].size_y_log2) - 1;
	texture_count++;

	return texture_id;
}

SBvoid
Texture::Delete(SBint texture_id)
{
	if (texture_id >= SB_MAX_TEXTURES) {
		return;
	}
	for (int i = 1; i < PSR_MAX_TEXTURE_SIZE_LOG2; i++)
	{
		if (texture[texture_id].lods_data[i] != NULL) {
			delete[] texture[texture_id].lods_data[i];
			texture[texture_id].lods_data[i] = NULL;
		}
	}
	if (texture[texture_id].palette != NULL) {
		delete[] texture[texture_id].palette;
		texture[texture_id].palette = NULL;
	}
	if (texture[texture_id].data != NULL) {
		delete[] texture[texture_id].data;
		texture[texture_id].data = NULL;
	}

	texture[texture_id].size_x = 0;
	texture[texture_id].size_y = 0;
	texture[texture_id].size_x_log2 = -1;
	texture[texture_id].size_y_log2 = -1;
	texture[texture_id].original_size_x = 0;
	texture[texture_id].original_size_y = 0;
	texture[texture_id].max_lod = -1;
	texture[texture_id].data = NULL;
	texture[texture_id].palette = NULL;
	texture[texture_id].IsColorMapped = false;
	memset(texture[texture_id].lods_data, 0, sizeof(texture[texture_id].lods_data));
}

SBint
Texture::SizeX(SBint texture_id) const
{
	return texture[texture_id].size_x;
}

SBint
Texture::SizeY(SBint texture_id) const
{
	return texture[texture_id].size_y;
}

SBint
Texture::OriginalSizeX(SBint texture_id) const
{
	return texture[texture_id].original_size_x;
}

SBint
Texture::OriginalSizeY(SBint texture_id) const
{
	return texture[texture_id].original_size_y;
}

SBint
Texture::MaxLod(SBint texture_id) const
{
	return texture[texture_id].max_lod;
}

SBint
Texture::SizeXLog2(SBint texture_id) const
{
	return texture[texture_id].size_x_log2;
}

SBint
Texture::SizeYLog2(SBint texture_id) const
{
	return texture[texture_id].size_y_log2;
}

const SBubyte*
Texture::GetData(SBint texture_id) const
{
	return texture[texture_id].data;
}

const SBubyte*
Texture::GetPalette(SBint texture_id) const
{
	return texture[texture_id].palette;
}

const SBubyte*
Texture::GetLodData(SBint texture_id, SBint lod) const
{
	return texture[texture_id].lods_data[lod];
}

SBboolean
Texture::IsColorMappedImage(SBint texture_id) const
{
	return texture[texture_id].IsColorMapped;
}

SBvoid
Texture::ConvertFromIndexedToRGBA(SBint texture_id)
{
	unsigned char* new_data = new unsigned char[texture[texture_id].size_x *
		texture[texture_id].size_y * 4];
	for (int i = 0; i < texture[texture_id].size_x * texture[texture_id].size_y; i++)
	{
		((int*)new_data)[i] =
			((int*)texture[texture_id].palette)[texture[texture_id].data[i]];
	}
	delete[] texture[texture_id].data;
	texture[texture_id].data = new_data;

	texture[texture_id].lods_data[0] = texture[texture_id].data;
	for (int i = 1; i < texture[texture_id].size_x_log2 && i < texture[texture_id].size_y_log2; i++)
	{
		int sx = texture[texture_id].size_x >> i;
		int sy = texture[texture_id].size_y >> i;
		delete[] texture[texture_id].lods_data[i];
		texture[texture_id].lods_data[i] = new unsigned char[sx * sy * 4];
		GenLod(texture_id, sx << 1, sy << 1, texture[texture_id].lods_data[i - 1],
			texture[texture_id].lods_data[i]);
	}
	texture[texture_id].max_lod = FastIntMin(texture[texture_id].size_x_log2,
		texture[texture_id].size_y_log2) - 1;

	delete[] texture[texture_id].palette;
	texture[texture_id].palette = NULL;
	texture[texture_id].IsColorMapped = false;

}

SBvoid
Texture::SetColorKeyToAlpha(SBint texture_id, const SBubyte* color_key, SBubyte alpha)
{
	int c = *((int*)color_key);
	unsigned char* pix = texture[texture_id].data, *pix_end =
		texture[texture_id].data + texture[texture_id].size_x *
		texture[texture_id].size_y * 4;
	for (; pix != pix_end; pix += 4)
	{
		if (c == *((int*)pix)) {
			pix[3] = alpha;
		}
	}
}

SBubyte
Texture::FindNearestColorInPalette(SBint texture_id, const SBubyte* color)
{
	SBubyte nearest_color = 0;
	SBint min_delta =
		FastIntAbs(color[0] - texture[texture_id].palette[0]) + FastIntAbs(color[1] -
			texture[texture_id].palette[1]) + FastIntAbs(color[2] -
				texture[texture_id].palette[2]);
	for (SBint i = 1, j = 4; i < 256; i++, j += 4)//scan all palette
	{
		SBint delta = FastIntAbs(color[0] - texture[texture_id].palette[j]) +
			FastIntAbs(color[1] - texture[texture_id].palette[j + 1]) +
			FastIntAbs(color[2] - texture[texture_id].palette[j + 2]);
		if (delta < min_delta)
		{
			min_delta = delta;
			nearest_color = i;
		}
	}
	return nearest_color;
}

// init inner texture data, copy in data and resize
SBvoid
Texture::ResizeToNearestPOTCeil(SBint texture_id, const SBubyte* pSource, SBint Width, SBint Height,
	SBboolean IndexedImage, Texture::ResizeMode ResizeMode, SBvoid** ppVoidBuffer)
{
	texture[texture_id].size_x_log2 = Log2Ceil(Width);
	texture[texture_id].size_y_log2 = Log2Ceil(Height);
	texture[texture_id].size_x = 1 << texture[texture_id].size_x_log2;
	texture[texture_id].size_y = 1 << texture[texture_id].size_y_log2;

	int tex_data_size = IndexedImage ? (texture[texture_id].size_x *
		texture[texture_id].size_y) : (texture[texture_id].size_x *
			texture[texture_id].size_y * 4);
	// data = (unsigned char*)malloc(tex_data_size);
	unsigned char* DrawPtr = (unsigned char*)*ppVoidBuffer;
	if (DrawPtr != NULL) { delete[] DrawPtr; }
	DrawPtr = new unsigned char[tex_data_size];
	*ppVoidBuffer = DrawPtr;

	unsigned char* ReadPtr = (unsigned char*)pSource;
	if (ReadPtr == NULL) {
		return;			// nothing to do
	}

	if (texture[texture_id].size_x == Width && texture[texture_id].size_y == Height) {			// simple copying of src texture data
		memcpy(DrawPtr, ReadPtr, tex_data_size);
		return;
	}

	// int x2x_new= 65536 * width / size_x;
	// int y2y_new= 65536 * height / size_y;
	int x2x_new = (65536 * Width) >> texture[texture_id].size_x_log2;
	int y2y_new = (65536 * Height) >> texture[texture_id].size_y_log2;

	if (!IndexedImage) {			// copy per int
		if (ResizeMode == Texture::RESIZE_STRETCH) {
			for (int y = 0; y < texture[texture_id].size_y; y++)
			{
				for (int x = 0; x < texture[texture_id].size_x; x++)
				{
					// make linear color interpolation
					int old_x = (x * x2x_new);
					int old_y = (y * y2y_new);
					int dx = (old_x >> 8) & 0xFF;
					int dy = (old_y >> 8) & 0xFF;
					old_x >>= 16; old_y >>= 16;
					int old_x1 = old_x + 1, old_y1 = old_y + 1;

					int dx1 = 255 - dx, dy1 = 255 - dy;

					int colors[16];
					int mixed_colors[8];
					int addr = (old_x + old_y * Width) << 2;
					colors[0] = ReadPtr[addr];
					colors[1] = ReadPtr[addr + 1];
					colors[2] = ReadPtr[addr + 2];
					colors[3] = ReadPtr[addr + 3];
					addr = (old_x1 + old_y * Width) << 2;
					colors[4] = ReadPtr[addr];
					colors[5] = ReadPtr[addr + 1];
					colors[6] = ReadPtr[addr + 2];
					colors[7] = ReadPtr[addr + 3];
					addr = (old_x + old_y1 * Width) << 2;
					colors[8] = ReadPtr[addr];
					colors[9] = ReadPtr[addr + 1];
					colors[10] = ReadPtr[addr + 2];
					colors[11] = ReadPtr[addr + 3];
					addr = (old_x1 + old_y1 * Width) << 2;
					colors[12] = ReadPtr[addr];
					colors[13] = ReadPtr[addr + 1];
					colors[14] = ReadPtr[addr + 2];
					colors[15] = ReadPtr[addr + 3];

					mixed_colors[0] = (colors[0] * dx1 + colors[4] * dx);
					mixed_colors[1] = (colors[1] * dx1 + colors[5] * dx);
					mixed_colors[2] = (colors[2] * dx1 + colors[6] * dx);
					mixed_colors[3] = (colors[3] * dx1 + colors[7] * dx);
					mixed_colors[4] = (colors[8] * dx1 + colors[12] * dx);
					mixed_colors[5] = (colors[9] * dx1 + colors[13] * dx);
					mixed_colors[6] = (colors[10] * dx1 + colors[14] * dx);
					mixed_colors[7] = (colors[11] * dx1 + colors[15] * dx);
					unsigned char* out_color = DrawPtr + (x + (y << texture[texture_id].size_x_log2));
					out_color[0] = (mixed_colors[0] * dy1 + mixed_colors[4] * dy) >> 16;
					out_color[1] = (mixed_colors[1] * dy1 + mixed_colors[5] * dy) >> 16;
					out_color[2] = (mixed_colors[2] * dy1 + mixed_colors[6] * dy) >> 16;
					out_color[3] = (mixed_colors[3] * dy1 + mixed_colors[7] * dy) >> 16;
					// nearest filter
					/*((int*)data)[ x + (y<<size_x_log2) ]=
					((int*)in_data)[ ((x*x2x_new)>>16) + ((y*y2y_new)>>16) * width ];*/
				}
			}
		}
		else {			// if stretch resize
			for (int y = 0; y < Height; y++)
			{
				for (int x = 0; x < Width; x++)
				{
					((int*)DrawPtr)[x + (y << texture[texture_id].size_x_log2)] =
						((int*)ReadPtr)[x + y * Width];
				}
			}

			int border_color;
			for (int x = 0; x < Width; x++)
			{
				border_color = ((int*)ReadPtr)[x + (Height - 1) * Width];
				for (int y = Height; y < texture[texture_id].size_y; y++)
				{
					((int*)DrawPtr)[x + (y << texture[texture_id].size_x_log2)] = border_color;
				}
			}

			for (int y = 0; y < Height; y++)
			{
				border_color = ((int*)ReadPtr)[(Width - 1) + y * Width];
				for (int x = Width; x < texture[texture_id].size_x; x++)
				{
					((int*)DrawPtr)[x + (y << texture[texture_id].size_x_log2)] = border_color;
				}
			}

			border_color = ((int*)ReadPtr)[(Width - 1) + (Height - 1) *
				Width];
			for (int y = Height; y < texture[texture_id].size_y; y++)
			{
				for (int x = Width; x < texture[texture_id].size_x; x++)
				{
					((int*)DrawPtr)[x + (y << texture[texture_id].size_x_log2)] = border_color;
				}
			}
		}
	}
	else {			// copy per byte
		if (ResizeMode == Texture::RESIZE_STRETCH) {
			for (int y = 0; y < texture[texture_id].size_y; y++)
			{
				for (int x = 0; x < texture[texture_id].size_x; x++)
				{
					DrawPtr[x + (y << texture[texture_id].size_x_log2)] = ReadPtr[((x * x2x_new) >> 16) +
						((y * y2y_new) >> 16) * Width];
				}
			}
		}
		else {
			for (int y = 0; y < Height; y++)
			{
				for (int x = 0; x < Width; x++)
				{
					DrawPtr[x + (y << texture[texture_id].size_x_log2)] = ReadPtr[x + y * Width];
				}
			}

			unsigned char border_color;
			for (int x = 0; x < Width; x++)
			{
				border_color = ReadPtr[x + (Height - 1) * Width];
				for (int y = Height; y < texture[texture_id].size_y; y++)
				{
					DrawPtr[x + (y << texture[texture_id].size_x_log2)] = border_color;
				}
			}

			for (int y = 0; y < Height; y++)
			{
				border_color = ReadPtr[(Width - 1) + y * Width];
				for (int x = Width; x < texture[texture_id].size_x; x++)
				{
					DrawPtr[x + (y << texture[texture_id].size_x_log2)] = border_color;
				}
			}

			border_color = ReadPtr[(Width - 1) + (Height - 1) *
				Width];
			for (int y = Height; y < texture[texture_id].size_y; y++)
			{
				for (int x = Width; x < texture[texture_id].size_x; x++)
				{
					DrawPtr[x + (y << texture[texture_id].size_x_log2)] = border_color;
				}
			}
		}
	}			// if palettized
}

SBvoid
Texture::GenLodPalettized(SBint texture_id, SBint sx, SBint sy, const SBubyte* in_data,
	SBubyte* out_data)
{
	SBubyte* dst = out_data;
	for (SBint y = 0; y < sy; y += 2)
		for (SBint x = 0; x < sx; x += 2, dst++)
		{
			int d_src = x + y * sx;
			int index = in_data[d_src] << 2;
			unsigned int color[4];
			color[0] = texture[texture_id].palette[index + 0];
			color[1] = texture[texture_id].palette[index + 1];
			color[2] = texture[texture_id].palette[index + 2];
			d_src++;
			index = in_data[d_src] << 2;
			color[0] += texture[texture_id].palette[index + 0];
			color[1] += texture[texture_id].palette[index + 1];
			color[2] += texture[texture_id].palette[index + 2];
			d_src += sx;
			index = in_data[d_src] << 2;
			color[0] += texture[texture_id].palette[index + 0];
			color[1] += texture[texture_id].palette[index + 1];
			color[2] += texture[texture_id].palette[index + 2];
			d_src--;
			index = in_data[d_src] << 2;
			color[0] += texture[texture_id].palette[index + 0];
			color[1] += texture[texture_id].palette[index + 1];
			color[2] += texture[texture_id].palette[index + 2];

			unsigned char c[] = {
				(color[0] >> 2) & 0xFF,
				(color[1] >> 2) & 0xFF,
				(color[2] >> 2) & 0xFF
			};
			*dst = FindNearestColorInPalette(texture_id, c);
		}
}

SBvoid
Texture::GenLod(SBint texture_id, SBint sx, SBint sy, const SBubyte* in_data,
	SBubyte* out_data)
{
	SBubyte* dst = out_data;
	for (SBint y = 0; y < sy; y += 2)
		for (SBint x = 0; x < sx; x += 2, dst += 4)
		{
			int d_src = (x + y * sx) << 2;
			unsigned int color[4];
			color[0] = in_data[d_src + 0];
			color[1] = in_data[d_src + 1];
			color[2] = in_data[d_src + 2];
			color[3] = in_data[d_src + 3];
			d_src += 4;
			color[0] += in_data[d_src + 0];
			color[1] += in_data[d_src + 1];
			color[2] += in_data[d_src + 2];
			color[3] += in_data[d_src + 3];
			d_src += sx << 2;
			color[0] += in_data[d_src + 0];
			color[1] += in_data[d_src + 1];
			color[2] += in_data[d_src + 2];
			color[3] += in_data[d_src + 3];
			d_src -= 4;
			color[0] += in_data[d_src + 0];
			color[1] += in_data[d_src + 1];
			color[2] += in_data[d_src + 2];
			color[3] += in_data[d_src + 3];

			dst[0] = color[0] >> 2;
			dst[1] = color[1] >> 2;
			dst[2] = color[2] >> 2;
			dst[3] = color[3] >> 2;
		}
}

void Texture::RGB2RGBS( int sx, int sy, unsigned char* in_out_data )
{
	unsigned char* data_end= in_out_data + sx*sy*4;
	for( unsigned char* d= in_out_data; d< data_end; d+=4 )
	{
		unsigned char s= FastIntMax( FastIntMax( d[0], d[1] ), FastIntMax( d[2], 1 ) );
		d[0]= ( 255u * d[0] ) / s;
		d[1]= ( 255u * d[1] ) / s;
		d[2]= ( 255u * d[2] ) / s;
		d[3]= s;
	}
}

void Texture::Convert2GRBS(SBint texture_id)
{
	for( int i= 0; i<= texture[texture_id].max_lod; i++ )
		RGB2RGBS( texture[texture_id].size_x>>i, texture[texture_id].size_y>>i,
			texture[texture_id].lods_data[i] );
}

void Texture::FindAndReplaceColor(SBint texture_id, const unsigned char* color_key,
	const unsigned char* new_color )
{
	int c0= *((int*)color_key);
	int c1= *((int*)new_color);
	unsigned char* pix= texture[texture_id].data, *pix_end= texture[texture_id].data +
		texture[texture_id].size_x * texture[texture_id].size_y * 4;
	for( ; pix!= pix_end; pix+=4 )
	{
		if( *((int*)pix) == c0 )
		{
			*((int*)pix)= c1;
		}
	}
}

void Texture::SwapRedBlueChannles(SBint texture_id)
{
	if(!texture[texture_id].IsColorMapped)
	{
		for( int i= 0; i<= texture[texture_id].max_lod; i++ )
		{
			unsigned char* d= texture[texture_id].lods_data[i];
			unsigned char* d_end= d + ((texture[texture_id].size_x *
				texture[texture_id].size_y*4)>>i);
			for( ; d!=d_end; d+=4 )
			{
				unsigned char tmp= d[0];
				d[0]= d[2];
				d[2]= tmp;
			}
		}
	}
	else
	{
		for( int i= 0; i< 256*4; i+= 4 )
		{
			unsigned char tmp= texture[texture_id].palette[i];
			texture[texture_id].palette[i]= texture[texture_id].palette[i+2];
			texture[texture_id].palette[i+2]= tmp;
		}
	}
}
