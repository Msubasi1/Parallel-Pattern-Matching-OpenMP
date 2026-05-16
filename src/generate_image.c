#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

// image data
typedef struct {
    uint16_t *data;
    int width;
    int height;
} Image;

// create image
Image* create_image(int width, int height) {
    Image *img = (Image*)malloc(sizeof(Image));
    img->width = width;
    img->height = height;
    img->data = (uint16_t*)calloc(width * height, sizeof(uint16_t));
    return img;
}

void free_image(Image *img) {
    if (img) {
        free(img->data);
        free(img);
    }
}

void set_pixel(Image *img, int x, int y, uint16_t value) {
    if (x >= 0 && x < img->width && y >= 0 && y < img->height) {
        img->data[y * img->width + x] = value;
    }
}

uint16_t get_pixel(Image *img, int x, int y) {
    if (x >= 0 && x < img->width && y >= 0 && y < img->height) {
        return img->data[y * img->width + x];
    }
    return 0;
}

//  5x5 pattern at specific location
void place_pattern(Image *img, int start_x, int start_y, uint16_t pattern[5][5]) {
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            set_pixel(img, start_x + j, start_y + i, pattern[i][j]);
        }
    }
}

// save image in binary file
int save_image(const char *filename, Image *img) {
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        printf("Error: Cannot create file %s\n", filename);
        return -1;
    }
    
    fwrite(&img->width, sizeof(int), 1, fp);
    fwrite(&img->height, sizeof(int), 1, fp);
    
    // pixel
    fwrite(img->data, sizeof(uint16_t), img->width * img->height, fp);
    
    fclose(fp);
    printf("Image saved: %s (%dx%d pixels)\n", filename, img->width, img->height);
    return 0;
}

Image* load_image(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        printf("Error: Cannot open file %s\n", filename);
        return NULL;
    }
    
    int width, height;
    fread(&width, sizeof(int), 1, fp);
    fread(&height, sizeof(int), 1, fp);
    
    Image *img = create_image(width, height);
    fread(img->data, sizeof(uint16_t), width * height, fp);
    
    fclose(fp);
    printf("Image loaded: %s (%dx%d pixels)\n", filename, width, height);
    return img;
}

void generate_test_image() {
    srand(time(NULL));
    
    // Create image (512x512 for testing)
    Image *img = create_image(512, 512);
    
    // Fill with random grayscale values
    for (int i = 0; i < img->height; i++) {
        for (int j = 0; j < img->width; j++) {
            set_pixel(img, j, i, rand() % 65536);
        }
    }
    
    // Define Pattern A (vertical line with cross)
    uint16_t pattern_A[5][5] = {
        {10000, 10000, 50000, 10000, 10000},
        {10000, 10000, 50000, 10000, 10000},
        {50000, 50000, 50000, 50000, 50000},
        {10000, 10000, 50000, 10000, 10000},
        {10000, 10000, 50000, 10000, 10000}
    };
    
    // Define Pattern B (diagonal)
    uint16_t pattern_B[5][5] = {
        {45000, 10000, 10000, 10000, 10000},
        {10000, 45000, 10000, 10000, 10000},
        {10000, 10000, 45000, 10000, 10000},
        {10000, 10000, 10000, 45000, 10000},
        {10000, 10000, 10000, 10000, 45000}
    };
    
    printf("Placing patterns at known locations:\n");
    
    place_pattern(img, 50, 50, pattern_A);
    printf("  Pattern A at (50, 50)\n");
    
    place_pattern(img, 200, 150, pattern_A);
    printf("  Pattern A at (200, 150)\n");
    
    place_pattern(img, 400, 300, pattern_A);
    printf("  Pattern A at (400, 300)\n");
    
    place_pattern(img, 100, 100, pattern_B);
    printf("  Pattern B at (100, 100)\n");
    
    place_pattern(img, 300, 250, pattern_B);
    printf("  Pattern B at (300, 250)\n");
    
    save_image("../images/test_image.bin", img);
    
    //dave patterns 
    Image *pat_A = create_image(5, 5);
    Image *pat_B = create_image(5, 5);
    
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            set_pixel(pat_A, j, i, pattern_A[i][j]);
            set_pixel(pat_B, j, i, pattern_B[i][j]);
        }
    }
    
    save_image("../images/pattern_A.bin", pat_A);
    save_image("../images/pattern_B.bin", pat_B);
    
    free_image(img);
    free_image(pat_A);
    free_image(pat_B);
}

int main() {
    generate_test_image();
    printf("\ntest image generated\n");
    printf("Files created in ../images/ directory:\n");
    
    return 0;
}
