#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <omp.h>

// image data
typedef struct {
    uint16_t *data;
    int width;
    int height;
} Image;

// results
typedef struct {
    int x;
    int y;
    char pattern; // 'A' or 'B'
} Match;

//create image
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

bool pattern_matches(Image *img, int start_x, int start_y, Image *pattern) {
    if (start_x + 5 > img->width || start_y + 5 > img->height) {
        return false;
    }
    
    // compare each pixel for 5x5 pattern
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

// dynamic scheduling
int search_pattern_parallel_dynamic(Image *img, Image *pattern, char pattern_name, Match **matches, int chunk_size) {
    int match_count = 0;
    int max_matches = 1000;
    *matches = (Match*)malloc(max_matches * sizeof(Match));
    
    // omp
    int num_threads;
    #pragma omp parallel
    {
        #pragma omp single
        {
            num_threads = omp_get_num_threads();
        }
    }
    
    Match **thread_matches = (Match**)malloc(num_threads * sizeof(Match*));
    int *thread_counts = (int*)calloc(num_threads, sizeof(int));
    int *thread_capacity = (int*)malloc(num_threads * sizeof(int));
    
    for (int i = 0; i < num_threads; i++) {
        thread_capacity[i] = 100;
        thread_matches[i] = (Match*)malloc(thread_capacity[i] * sizeof(Match));
    }
    
    // rows are assigned dynamically to threats
    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        
        #pragma omp for schedule(dynamic, chunk_size) nowait
        for (int y = 0; y <= img->height - 5; y++) {
            for (int x = 0; x <= img->width - 5; x++) {
                if (pattern_matches(img, x, y, pattern)) {
                    // Store in thread-local array
                    if (thread_counts[tid] >= thread_capacity[tid]) {
                        thread_capacity[tid] *= 2;
                        thread_matches[tid] = (Match*)realloc(thread_matches[tid], 
                                                              thread_capacity[tid] * sizeof(Match));
                    }
                    
                    thread_matches[tid][thread_counts[tid]].x = x;
                    thread_matches[tid][thread_counts[tid]].y = y;
                    thread_matches[tid][thread_counts[tid]].pattern = pattern_name;
                    thread_counts[tid]++;
                }
            }
        }
    }
    
    // all together results
    for (int i = 0; i < num_threads; i++) {
        if (match_count + thread_counts[i] >= max_matches) {
            max_matches = match_count + thread_counts[i] + 100;
            *matches = (Match*)realloc(*matches, max_matches * sizeof(Match));
        }
        
        for (int j = 0; j < thread_counts[i]; j++) {
            (*matches)[match_count++] = thread_matches[i][j];
        }
        
        free(thread_matches[i]);
    }
    
    free(thread_matches);
    free(thread_counts);
    free(thread_capacity);
    
    return match_count;
}

int main(int argc, char *argv[]) {
    double start_time, end_time;
    // default chunk size
    int chunk_size = 10;
    
    // get chunk size 
    if (argc > 1) {
        chunk_size = atoi(argv[1]);
        if (chunk_size < 1) chunk_size = 10;
    }
    

    printf("load test image\n");
    Image *img = load_image("../images/test_image.bin");
    if (!img) {
        return 1;
    }
    
    printf("loadpatterns\n");
    Image *pattern_A = load_image("../images/pattern_A.bin");
    Image *pattern_B = load_image("../images/pattern_B.bin");
    
    if (!pattern_A || !pattern_B) {
        free_image(img);
        return 1;
    }
    
    // Pattern A
    Match *matches_A = NULL;
    start_time = omp_get_wtime();
    int count_A = search_pattern_parallel_dynamic(img, pattern_A, 'A', &matches_A, chunk_size);
    end_time = omp_get_wtime();
    double time_A = end_time - start_time;  
    
    for (int i = 0; i < count_A; i++) {
        printf("  Pattern a found at position (%d, %d)\n", matches_A[i].x, matches_A[i].y);
    }
    printf("\n");
    
    // Pattern B
    Match *matches_B = NULL;
    start_time = omp_get_wtime();
    int count_B = search_pattern_parallel_dynamic(img, pattern_B, 'B', &matches_B, chunk_size);
    end_time = omp_get_wtime();
    double time_B = end_time - start_time; 

        
    for (int i = 0; i < count_B; i++) {
        printf("  Pattern B found at position (%d, %d)\n", matches_B[i].x, matches_B[i].y);
    }
    printf("\n");
    
    printf("pattern A: %d matches\n", count_A);
    printf("pattern B: %d matches\n", count_B);
    printf("sum of the matches found: %d\n", count_A + count_B);
    printf("Total execution time: %.6f seconds\n", time_A + time_B); 
    
    // free
    free(matches_A);
    free(matches_B);
    free_image(img);
    free_image(pattern_A);
    free_image(pattern_B);
    
    return 0;
}
