#include "r_local.h"
#include "rasterizer/texture.h"

#define	MAX_RIMAGES	1024
image_t		r_images[MAX_RIMAGES];
image_t		white_image;
Texture		textures[MAX_RIMAGES];
Texture		white_texture;
int			numr_images;

/*
=================================================================

PCX LOADING

=================================================================
*/

/*
==============
LoadPCX
==============
*/

void LoadPCX(char *filename, byte **pic, byte **palette, int *width, int *height)
{
	byte *raw;
	pcx_t *pcx;
	int		x, y;
	int		len;
	int		dataByte, runLength;
	byte *out, *pix;

	*pic = NULL;
	//
	// load the file
	//
	len = ri.FS_LoadFile(filename, (void **)&raw);
	if (!raw)
	{
		ri.Con_Printf(PRINT_DEVELOPER, "Bad pcx file %s\n", filename);
		return;
	}

	//
	// parse the PCX file
	//
	pcx = (pcx_t *)raw;

	pcx->xmin = LittleShort(pcx->xmin);
	pcx->ymin = LittleShort(pcx->ymin);
	pcx->xmax = LittleShort(pcx->xmax);
	pcx->ymax = LittleShort(pcx->ymax);
	pcx->hres = LittleShort(pcx->hres);
	pcx->vres = LittleShort(pcx->vres);
	pcx->bytes_per_line = LittleShort(pcx->bytes_per_line);
	pcx->palette_type = LittleShort(pcx->palette_type);

	raw = &pcx->data;

	if (pcx->manufacturer != 0x0a
		|| pcx->version != 5
		|| pcx->encoding != 1
		|| pcx->bits_per_pixel != 8
		|| pcx->xmax >= 640
		|| pcx->ymax >= 480)
	{
		ri.Con_Printf(PRINT_ALL, "Bad pcx file %s\n", filename);
		return;
	}

	out = (byte *)malloc((pcx->ymax + 1) * (pcx->xmax + 1));

	*pic = out;

	pix = out;

	if (palette)
	{
		*palette = (byte *)malloc(768);
		memcpy(*palette, (byte *)pcx + len - 768, 768);
	}

	if (width)
		*width = pcx->xmax + 1;
	if (height)
		*height = pcx->ymax + 1;

	pix += (pcx->xmax + 1) * pcx->ymax;
	for (y = 0; y <= pcx->ymax; y++, pix -= pcx->xmax + 1/*pix+=pcx->xmax+1*/)
	{
		for (x = 0; x <= pcx->xmax; )
		{
			dataByte = *raw++;

			if ((dataByte & 0xC0) == 0xC0)
			{
				runLength = dataByte & 0x3F;
				dataByte = *raw++;
			}
			else
				runLength = 1;

			while (runLength-- > 0)
				pix[x++] = dataByte;
		}

	}

	if (raw - (byte *)pcx > len)
	{
		ri.Con_Printf(PRINT_DEVELOPER, "PCX file %s was malformed", filename);
		free(*pic);
		*pic = NULL;
	}

	ri.FS_FreeFile(pcx);
}

/*
=========================================================

TARGA LOADING

=========================================================
*/

typedef struct _TargaHeader {
	unsigned char 	id_length, colormap_type, image_type;
	unsigned short	colormap_index, colormap_length;
	unsigned char	colormap_size;
	unsigned short	x_origin, y_origin, width, height;
	unsigned char	pixel_size, attributes;
} TargaHeader;


/*
=============
LoadTGA
=============
*/
void LoadTGA(char *name, byte **pic, int *width, int *height)
{
	int		columns, rows, numPixels;
	byte *pixbuf;
	int		row, column;
	byte *buf_p;
	byte *buffer;
	int		length;
	TargaHeader		targa_header;
	byte *targa_rgba;

	*pic = NULL;

	//
	// load the file
	//
	length = ri.FS_LoadFile(name, (void **)&buffer);
	if (!buffer)
	{
		ri.Con_Printf(PRINT_DEVELOPER, "Bad tga file %s\n", name);
		return;
	}

	buf_p = buffer;

	targa_header.id_length = *buf_p++;
	targa_header.colormap_type = *buf_p++;
	targa_header.image_type = *buf_p++;

	targa_header.colormap_index = LittleShort(*((short *)buf_p));
	buf_p += 2;
	targa_header.colormap_length = LittleShort(*((short *)buf_p));
	buf_p += 2;
	targa_header.colormap_size = *buf_p++;
	targa_header.x_origin = LittleShort(*((short *)buf_p));
	buf_p += 2;
	targa_header.y_origin = LittleShort(*((short *)buf_p));
	buf_p += 2;
	targa_header.width = LittleShort(*((short *)buf_p));
	buf_p += 2;
	targa_header.height = LittleShort(*((short *)buf_p));
	buf_p += 2;
	targa_header.pixel_size = *buf_p++;
	targa_header.attributes = *buf_p++;

	if (targa_header.image_type != 2
		&& targa_header.image_type != 10)
		ri.Sys_Error(ERR_DROP, "LoadTGA: Only type 2 and 10 targa RGB images supported\n");

	if (targa_header.colormap_type != 0
		|| (targa_header.pixel_size != 32 && targa_header.pixel_size != 24))
		ri.Sys_Error(ERR_DROP, "LoadTGA: Only 32 or 24 bit images supported (no colormaps)\n");

	columns = targa_header.width;
	rows = targa_header.height;
	numPixels = columns * rows;

	if (width)
		*width = columns;
	if (height)
		*height = rows;

	targa_rgba = (byte *)malloc(numPixels * 4);
	*pic = targa_rgba;

	if (targa_header.id_length != 0)
		buf_p += targa_header.id_length;  // skip TARGA image comment

	if (targa_header.image_type == 2) {  // Uncompressed, RGB images
		for (row = rows - 1; row >= 0; row--) {
			pixbuf = targa_rgba + row * columns * 4;
			for (column = 0; column < columns; column++) {
				unsigned char red = 0, green = 0, blue = 0, alphabyte = 0;
				switch (targa_header.pixel_size) {
				case 24:

					blue = *buf_p++;
					green = *buf_p++;
					red = *buf_p++;
					*pixbuf++ = red;
					*pixbuf++ = green;
					*pixbuf++ = blue;
					*pixbuf++ = 255;
					break;
				case 32:
					blue = *buf_p++;
					green = *buf_p++;
					red = *buf_p++;
					alphabyte = *buf_p++;
					*pixbuf++ = red;
					*pixbuf++ = green;
					*pixbuf++ = blue;
					*pixbuf++ = alphabyte;
					break;
				}
			}
		}
	}
	else if (targa_header.image_type == 10) {   // Runlength encoded RGB images
		unsigned char red = 0, green = 0, blue = 0, alphabyte = 0, packetHeader, packetSize, j;
		for (row = rows - 1; row >= 0; row--) {
			pixbuf = targa_rgba + row * columns * 4;
			for (column = 0; column < columns; ) {
				packetHeader = *buf_p++;
				packetSize = 1 + (packetHeader & 0x7f);
				if (packetHeader & 0x80) {        // run-length packet
					switch (targa_header.pixel_size) {
					case 24:
						blue = *buf_p++;
						green = *buf_p++;
						red = *buf_p++;
						alphabyte = 255;
						break;
					case 32:
						blue = *buf_p++;
						green = *buf_p++;
						red = *buf_p++;
						alphabyte = *buf_p++;
						break;
					}

					for (j = 0; j < packetSize; j++) {
						*pixbuf++ = red;
						*pixbuf++ = green;
						*pixbuf++ = blue;
						*pixbuf++ = alphabyte;
						column++;
						if (column == columns) { // run spans across rows
							column = 0;
							if (row > 0)
								row--;
							else
								goto breakOut;
							pixbuf = targa_rgba + row * columns * 4;
						}
					}
				}
				else {                            // non run-length packet
					for (j = 0; j < packetSize; j++) {
						switch (targa_header.pixel_size) {
						case 24:
							blue = *buf_p++;
							green = *buf_p++;
							red = *buf_p++;
							*pixbuf++ = red;
							*pixbuf++ = green;
							*pixbuf++ = blue;
							*pixbuf++ = 255;
							break;
						case 32:
							blue = *buf_p++;
							green = *buf_p++;
							red = *buf_p++;
							alphabyte = *buf_p++;
							*pixbuf++ = red;
							*pixbuf++ = green;
							*pixbuf++ = blue;
							*pixbuf++ = alphabyte;
							break;
						}
						column++;
						if (column == columns) { // pixel packet run spans across rows
							column = 0;
							if (row > 0)
								row--;
							else
								goto breakOut;
							pixbuf = targa_rgba + row * columns * 4;
						}
					}
				}
			}
		breakOut:;
		}
	}

	ri.FS_FreeFile(buffer);
}


/*
================
R_LoadWal
================
*/

void R_LoadWal(char *name, image_t *image)
{
	miptex_t *mt;
	int			ofs;
	//image_t		*image;
	int			size;

	ri.FS_LoadFile(name, (void **)&mt);
	if (!mt)
	{
		ri.Con_Printf(PRINT_ALL, "R_LoadWal: can't load %s\n", name);
		return;
	}
	/*
		image = R_FindFreeImage ();*/
	strcpy(image->name, name);
	image->width = LittleLong(mt->width);
	image->height = LittleLong(mt->height);
	image->type = it_wall;

	size = image->width * image->height * (256 + 64 + 16 + 4) / 256;
	image->pixels[0] = (byte *)malloc(size);
	image->pixels[1] = image->pixels[0] + image->width * image->height;
	image->pixels[2] = image->pixels[1] + image->width * image->height / 4;
	image->pixels[3] = image->pixels[2] + image->width * image->height / 16;

	ofs = LittleLong(mt->offsets[0]);
	memcpy(image->pixels[0], (byte *)mt + ofs, size);

	ri.FS_FreeFile((void *)mt);

}

void InitWhiteImage()
{
	const int white_tex_size = 16;

	white_image.height = white_tex_size;
	white_image.width = white_tex_size;
	white_image.pixels[0] = (byte *)malloc(white_tex_size * white_tex_size);

	static unsigned char white_img_data[white_tex_size * white_tex_size * 4];
	memset(white_img_data, 128, sizeof(white_img_data));

	white_texture.Create(white_tex_size, white_tex_size, NULL, white_img_data, Texture::RESIZE_NO, false);
}

image_t *
R_FindFreeImage()
{
	for (int i = 0; i < MAX_RIMAGES; i++)
	{
		if (r_images[i].registration_sequence == 0) {			// free image
			if (i == numr_images) {
				numr_images++;
			}
			return r_images + i;
		}
	}
	ri.Sys_Error(ERR_DROP, "MAX_RIMAGES");
	return NULL;
}

Texture *
R_FindTexture(image_t *image)
{
	int i = image - r_images;
	if (i >= 0 && i < MAX_RIMAGES) {
		return textures + i;
	}

	if (white_texture.GetData() == NULL) {
		InitWhiteImage();
	}
	return &white_texture;
}

Texture *
R_FindTexture(char *name)
{
	for (int i = 0; i < numr_images; i++)
	{
		if (!strcmp(name, r_images[i].name)) {
			r_images[i].registration_sequence = registration_sequence;
			return textures + i;
		}
	}

	if (white_texture.GetData() == NULL) {
		InitWhiteImage();
	}
	return &white_texture;
}

int
R_GetImageIndex(image_t *image)
{
	int i = image - r_images;
	if (i < 0) {
		i = 0;
	}
	if (i >= MAX_RIMAGES) {
		i = MAX_RIMAGES - 1;
	}
	return i;
}

extern "C" image_t *
R_FindImage(char *name, imagetype_t type)
{
	bool ResizeToPowerOfTwo = false;
	bool ConvertToRGBA = false;

	for (int i = 0; i < numr_images; i++)
	{
		if (!strcmp(name, r_images[i].name)) {
			r_images[i].registration_sequence = registration_sequence;
			return r_images + i;
		}
	}

	image_t *img = R_FindFreeImage();
	int len = strlen(name);
	if (!strcmp(name + len - 4, ".tga")) {
		// TODO: LoadTGA
		ResizeToPowerOfTwo = true;
		ConvertToRGBA = false;
	} else if (!strcmp(name + len - 4, ".pcx")) {
		LoadPCX(name, img->pixels, NULL, &img->width, &img->height);
		img->registration_sequence = registration_sequence;
		strcpy(img->name, name);
		img->type = type;
		if (type == it_skin) {
			ResizeToPowerOfTwo = true;
		}
		ConvertToRGBA = true;
	} else if (!strcmp(name + len - 4, ".wal")) {
		R_LoadWal(name, img);
		img->registration_sequence = registration_sequence;
		ResizeToPowerOfTwo = true;
		ConvertToRGBA = false;
	} else {
		return NULL;
	}

	img->transparent = false;
	for (int i = 0; i < img->width * img->height; i++)
	{
		if (img->pixels[0][i] == 255) {			// transparent
			img->transparent = true;
			break;
		}
	}

	bool BuildPaletteLods = r_palettized_textures->value != 0.0f &&
		type == it_wall;

	int t = img - r_images;

	Texture::ResizeMode ResizeMode;
	if (ResizeToPowerOfTwo) {
		if (type == it_skin) {
			ResizeMode = Texture::RESIZE_FILL;
		} else {
			ResizeMode = Texture::RESIZE_STRETCH;
		}
	} else {
		ResizeMode = Texture::RESIZE_NO;
	}

	textures[t].Create(img->width, img->height,
		(unsigned char *)d_8to24table, img->pixels[0], ResizeMode,
		BuildPaletteLods);

	if (ConvertToRGBA || r_palettized_textures->value == 0.0f) {
		textures[t].ConvertFromIndexedToRGBA();
		if (img->transparent) {
			int alpha_color = d_8to24table[255];
			textures[t].SetColorKeyToAlpha((unsigned char *)&alpha_color, 255);
		}
	}

	strcpy(img->name, name);

	return img;
}

extern "C" void
R_FreeUnusedImages()
{
	for (int i = 0; i < numr_images; i++)
	{
		image_t *img = r_images + i;

		if (img->type == it_pic) {
			continue;
		}
		if (img->registration_sequence == 0) {			// free image
			continue;
		}
		if (img->registration_sequence != registration_sequence) {
			img->registration_sequence = 0;
			free(img->pixels[0]);
			memset(img, 0, sizeof(image_t));
			// free this image
			// TODO - do free work
		}
	}
}