#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

//Args are hard coded
//Input ratio Line 157
//Input flie 1 Line 162
//Input file 2 Line 174
//Output file Line 184

typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef unsigned int LONG;

typedef struct tagBITMAPFILEHEADER 
{
    WORD bfType;  
    DWORD bfSize;  
    WORD bfReserved1;  
    WORD bfReserved2;  
    DWORD bfOffBits;  
} BMPFileHeader;

typedef struct tagBITMAPINFOHEADER 
{
    DWORD biSize;       
    LONG biWidth;
    LONG biHeight;  
    WORD biPlanes; 
    WORD biBitCount; 
    DWORD biCompression;
    DWORD biSizeImage; 
    LONG biXPelsPerMeter; 
    LONG biYPelsPerMeter; 
    DWORD biClrUsed;       
    DWORD biClrImportant; 
} BMPInfoHeader;

void readFileHeader(BMPFileHeader *imgp, FILE *fp) 
{
    fread(&(imgp->bfType), 1, sizeof(WORD), fp);
    fread(&(imgp->bfSize), 1, sizeof(DWORD), fp);
    fread(&(imgp->bfReserved1), 1, sizeof(WORD), fp);
    fread(&(imgp->bfReserved2), 1, sizeof(WORD), fp);
    fread(&(imgp->bfOffBits), 1, sizeof(DWORD), fp);
}

void readFileInfoHeader(BMPInfoHeader *imgp, FILE *fp) 
{
    fread(&(imgp->biSize), 1, sizeof(DWORD), fp);
    fread(&(imgp->biWidth), 1, sizeof(LONG), fp);
    fread(&(imgp->biHeight), 1, sizeof(LONG), fp);
    fread(&(imgp->biPlanes), 1, sizeof(WORD), fp);
    fread(&(imgp->biBitCount), 1, sizeof(WORD), fp);
    fread(&(imgp->biCompression), 1, sizeof(DWORD), fp);
    fread(&(imgp->biSizeImage), 1, sizeof(DWORD), fp);
    fread(&(imgp->biXPelsPerMeter), 1, sizeof(LONG), fp);
    fread(&(imgp->biYPelsPerMeter), 1, sizeof(LONG), fp);
    fread(&(imgp->biClrUsed), 1, sizeof(DWORD), fp);
    fread(&(imgp->biClrImportant), 1, sizeof(DWORD), fp);
}   

void readImage(int imgsize, int space, BYTE *imgdata, FILE *fp) 
{
    fseek(fp, space, SEEK_SET);
    fread(imgdata, 1, imgsize, fp);
}

BYTE getColor(BYTE *imgdata, int x, int y, int imgwidth, int imgheight, int offset) 
{
    int padding, BPL;
    BYTE pixel_color;
    padding = (imgwidth * 3) % 4;
    BPL = imgwidth * 3;
    if (padding != 0) 
        BPL = BPL + 4 - padding; 
    pixel_color = imgdata[x*3 + y*BPL + offset];
    return pixel_color;
}

BYTE calculateColor(unsigned char *imgdata, float x, float y, int imgwidth, int imgheight, int offset) 
{
    int padding, x1, x2, y1, y2;
    float x3, y3;
    BYTE x1y1, x1y2, x2y1, x2y2, topx, bottomx, res;
    padding = (imgwidth * 3) % 4; 
    x1 = (int) x;
    x2 = x1 + 1;
    x2 = (x2 > imgwidth) ? imgwidth : x2;
    x3 = x - x1;
    y1 = (int) y;
    y2 = y1 + 1;
    y2 = (y2 > imgheight) ? imgheight : y2;
    y3 = y - y1;
    x1y1 = getColor(imgdata, x1, y1, imgwidth, imgheight, offset);
    x1y2 = getColor(imgdata, x1, y2, imgwidth, imgheight, offset);
    x2y1 = getColor(imgdata, x2, y1, imgwidth, imgheight, offset);
    x2y2 = getColor(imgdata, x2, y2, imgwidth, imgheight, offset);
    topx = x1y1 * (1 - x3) + x2y1 * x3;
    bottomx= x1y2 * (1 - x3) + x2y2 * x3;
    res = topx * (1 - y3) + bottomx * y3;
    return res;
}

void createImage(BYTE *outdata, BYTE *bigger, BYTE *smaller, float ratio, int width, int height, int width2, int height2, float xratio, float yratio) 
{
    int x,y, padding, BPL;
    padding = (width * 3) % 4;
    BPL = width * 3;
    if (padding != 0)
        BPL = BPL + 4 - padding;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            BYTE greenres, blueres, redres;
            float smallx = x * xratio;
            float smally = y * yratio;
            BYTE green1 = calculateColor(smaller, smallx, smally, width2, height2, 1);
            BYTE blue1 = calculateColor(smaller, smallx, smally, width2, height2, 2);
            BYTE red1= calculateColor(smaller, smallx, smally, width2, height2, 0);
            BYTE green = getColor(bigger, x, y, width, height, 1);
            BYTE blue = getColor(bigger, x, y, width, height, 2);
            BYTE red = getColor(bigger, x, y, width, height, 0);
            greenres = green * ratio + green1 * (1 - ratio);
            blueres = blue * ratio + blue1 * (1 - ratio);
            redres = red * ratio + red1 * (1 - ratio);
            outdata[x*3 + y*BPL + 1] = greenres;
            outdata[x*3 + y*BPL + 2] = blueres;
            outdata[x*3 + y*BPL + 0] = redres;
        }
    }
}

void writeHeader(FILE *outp, BMPFileHeader *fileheader, BMPInfoHeader *fileinfoheader) 
{
    fseek(outp, 0, SEEK_SET);
    fwrite(&(fileheader->bfType), 1, sizeof(WORD), outp);
    fseek(outp, 2, SEEK_SET);
    fwrite(&(fileheader->bfSize), 1, sizeof(DWORD), outp);
    fseek(outp, 6, SEEK_SET);
    fwrite(&(fileheader->bfReserved1), 1, sizeof(WORD), outp);
    fseek(outp, 8, SEEK_SET);
    fwrite(&(fileheader->bfReserved2), 1, sizeof(WORD), outp);
    fseek(outp, 10, SEEK_SET);
    fwrite(&(fileheader->bfOffBits), 1, sizeof(DWORD), outp);
    fseek(outp, 14, SEEK_SET);
    fwrite(fileinfoheader, 1, fileinfoheader->biSize, outp);  
}

int main() 
{
    float ratio, xratio, yratio;
    int imgsize, imgsize1, biggersize, space, biggerwidth, biggerheight, smallerwidth, smallerheight;;
    BYTE *imgdata, *imgdata1, *imgoutdata;
    FILE *imgp1; 
    FILE *outp;
  
    ratio = 0.1;

    BMPFileHeader *imgheader = (BMPFileHeader *) malloc(sizeof(BMPFileHeader));
    BMPInfoHeader *imginfoheader = (BMPInfoHeader *) malloc(sizeof(BMPInfoHeader));
    FILE *imgp;
    if ((imgp = fopen("tunnel.bmp", "rb")) == NULL) 
    {
        printf("File name not found.\n");
        return 0;
    }
    readFileHeader(imgheader, imgp);
    readFileInfoHeader(imginfoheader, imgp);
    imgsize = imginfoheader->biSizeImage;
    imgdata = (BYTE *)malloc(imgsize);
    readImage(imgsize, imgheader->bfOffBits, imgdata, imgp);
    BMPFileHeader *imgheader1 = (BMPFileHeader *) malloc(sizeof(BMPFileHeader));
    BMPInfoHeader *imginfoheader1 = (BMPInfoHeader *) malloc(sizeof(BMPInfoHeader));
    if ((imgp1 = fopen("jar.bmp", "rb")) == NULL) 
    {
        printf("File name not found.\n");
        return 0;
    }
    readFileHeader(imgheader1, imgp1);
    readFileInfoHeader(imginfoheader1, imgp1);
    imgsize1 = imginfoheader1->biSizeImage;
    imgdata1 = (BYTE *)malloc(imgsize1);
    readImage(imgsize1, imgheader1->bfOffBits, imgdata1, imgp1);
    if ((outp = fopen("New_Image.bmp", "wb")) == NULL)
    {
        printf("Outputfile not found.\n");
        return 0;
    }
    biggersize = (imgsize > imgsize1) ? imgsize : imgsize1;
    imgoutdata = (BYTE *) malloc(biggersize);
    if (imgsize >= imgsize1) 
    {
        space = imgheader->bfOffBits;
        xratio = (float) imginfoheader1->biWidth / (int) imginfoheader->biWidth;
        yratio = (float) imginfoheader1->biHeight / (int) imginfoheader->biHeight;
        biggerwidth = imginfoheader->biWidth;
        biggerheight = imginfoheader->biHeight;
        smallerwidth = imginfoheader1->biWidth;
        smallerheight = imginfoheader1->biHeight;
        createImage(imgoutdata, imgdata, imgdata1, ratio, biggerwidth, biggerheight, smallerwidth, smallerheight, xratio, yratio);
        writeHeader(outp, imgheader, imginfoheader);
    }
    else
    {
        space = imgheader1->bfOffBits;
        xratio = (float) imginfoheader->biWidth / (int) imginfoheader1->biWidth;
        yratio = (float) imginfoheader->biHeight / (int) imginfoheader1->biHeight;
        biggerwidth = imginfoheader1->biWidth;
        biggerheight = imginfoheader1->biHeight;
        smallerwidth = imginfoheader->biWidth;
        smallerheight = imginfoheader->biHeight;
        createImage(imgoutdata, imgdata1, imgdata, (1 - ratio), biggerwidth, biggerheight, smallerwidth, smallerheight, xratio, yratio);
        writeHeader(outp, imgheader1, imginfoheader1);
    }
    fwrite(imgoutdata, biggersize, 1, outp);
    free(imgheader);
    free(imginfoheader);
    free(imgdata);
    free(imgheader1);
    free(imginfoheader1);
    free(imgdata1);
    free(imgoutdata);
    fclose(outp);
    fclose(imgp);
    fclose(imgp1);
}