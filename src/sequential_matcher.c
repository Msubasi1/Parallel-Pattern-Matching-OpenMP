#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>

// image data
typedef struct {
    uint16_t *data;
    int width;
    int height;
} Image;

//results
typedef struct {
    int x;
    int y;
    char pattern;
} Match;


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

uint16_t get_pixel(Image *img, int x, int y) {
    if (x >= 0 && x < img->width && y >= 0 && y < img->height) {
        return img->data[y * img->width + x];
    }
    return 0;
}

// load image from binary file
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
    return img;
}

// check if pattern matches at the position
bool pattern_matches(Image *img, int start_x, int start_y, Image *pattern) {
    if (start_x + 5 > img->width || start_y + 5 > img->height) {
        return false;
    }
    
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            uint16_t img_pixel = get_pixel(img, start_x + j, start_y + i);
            uint16_t pat_pixel = get_pixel(pattern, j, i);
            
            if (img_pixel != pat_pixel) {
                return false;
            }
        }
    }
    
    return true;
}

// search for pattern in fukk image
int search_pattern_sequential(Image *img, Image *pattern, char pattern_name, Match **matches) {
    int match_count = 0;
    //Default
    int max_matches = 1000; 
    *matches = (Match*)malloc(max_matches * sizeof(Match));
    
    // search in all possible positions
    for (int y = 0; y <= img->height - 5; y++) {
        for (int x = 0; x <= img->width - 5; x++) {
            if (pattern_matches(img, x, y, pattern)) {
                if (match_count >= max_matches) {
                    max_matches *= 2;
                    *matches = (Match*)realloc(*matches, max_matches * sizeof(Match));
                }
                
                (*matches)[match_count].x = x;
                (*matches)[match_count].y = y;
                (*matches)[match_count].pattern = pattern_name;
                match_count++;
            }
        }
    }
    
    return match_count;
}

int main(int argc, char *argv[]) {
    clock_t start, end;
    double cpu_time_used;
    
    
    // load image
    Image *img = load_image("../images/test_image.bin");
    if (!img) {
        return 1;
    }    
    // load patterns
    Image *pattern_A = load_image("../images/pattern_A.bin");
    Image *pattern_B = load_image("../images/pattern_B.bin");
    
    if (!pattern_A || !pattern_B) {
        free_image(img);
        return 1;
    }
    
    //pattern A
    Match *matches_A = NULL;
    start = clock();
    int count_A = search_pattern_sequential(img, pattern_A, 'A', &matches_A);
    end = clock();
    cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
    
    for (int i = 0; i < count_A; i++) {
        printf("  Pattern A found at position (%d, %d)\n", matches_A[i].x, matches_A[i].y);
    }
    printf("\n");
    
    // B
    Match *matches_B = NULL;
    start = clock();
    int count_B = search_pattern_sequential(img, pattern_B, 'B', &matches_B);
    end = clock();
    cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
    
    for (int i = 0; i < count_B; i++) {
        printf("  Pattern B found at position (%d, %d)\n", matches_B[i].x, matches_B[i].y);
    }
    printf("\n");
    
    printf("  Pattern A: %d numbers\n", count_A);
    printf("  Pattern B: %d numbers\n", count_B);
    printf("Total numbers found: %d\n", count_A + count_B);
    printf("Total execution time: %.6f seconds\n", cpu_time_used); 

    
    free(matches_A);
    free(matches_B);
    free_image(img);
    free_image(pattern_A);
    free_image(pattern_B);
    
    return 0;
}
