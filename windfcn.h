#include <sndfile.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define MAX_STR 999
#define MIN_STR 200
#define WELCOME_STR "\nWindow Function tool (WindFcn). Created by Yiannis Michael (ymich9963), 2025.\n\nUse '--version' for version information, or '--help' for the list of options.\n\nBasic usage 'WindFcn <Input audio file or CSV file or CSV string> [options]. For list of options use '--help'.\n"
#define VERSION_STR "\nwindfcn v0.1.0.\n\n"
#define SND_MAJOR_FORMAT_NUM 27
#define SND_SUBTYPE_NUM 36

/* Check macros */
/* Check response from sscanf */
#define	CHECK_RES(x) ({ if (!(x)) { \
							fprintf(stderr, "Argument entered was wrong...\n"); \
							return 1; \
						} \
					  })

/* Check if an error occured to exit program */
#define	CHECK_ERR(x) ({ if ((x)) { \
							exit(EXIT_FAILURE); \
						} \
					  })

/* Check if a function returns failure */
#define	CHECK_RET(x) ({ if ((x)) { \
							return 1; \
						} \
					  })

/* Check the quiet flag and output a simple sting */
#define	STATUS(x, string) ({ if ((!x)) { \
        printf(string); \
        } \
        })

/* Check string length */
#define	CHECK_STR_LEN(x) ({ if (strlen((x)) > MAX_STR) { \
							fprintf(stderr, "Argument string length was too large. Max is %d.\n", MAX_STR); \
							return 1; \
						} \
					  })

typedef struct WindFcn_Config windfcn_config_t;

typedef struct WindFcn_Config {
    /* Buffers */
    char ibuff[MAX_STR];
    char ofile[MAX_STR];

    /* Audio file vars */
    uint8_t channels;
    size_t total_samples; 

    /* Format specifier vars */
    char format[9];         // Format string for the output precision
    uint8_t precision;

    /* Flags */
    uint8_t info_flag;
    uint8_t input_flag;
    uint8_t quiet_flag;

    /* Function pointers */
    int (*inp)(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double** x);
    void (*window)(windfcn_config_t* windfcn_conf, double* x);
    int (*outp)(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double* x);
} windfcn_config_t;

/**
 * @brief Set default values to make sure WindFcn runs correctly.
 *
 * @param windfcn_conf WindFcn Config struct.
 */
void set_defaults(windfcn_config_t* windfcn_conf);

/**
 * @brief Get the options specified from the CLI.
 *
 * @param argc Option count.
 * @param argv Option string array.
 * @param windfcn_conf WindFcn Config struct.
 * @return Success or failure.
 */
int get_options(int argc, char** argv, windfcn_config_t* windfcn_conf);
/**
 * @brief Read the input and decide how to treat it.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @return Success or failure.
 */
int read_input(windfcn_config_t* windfcn_conf);

/**
 * @brief Select the output format.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param strval Option value.
 * @return Success or failure.
 */
int select_output_format(windfcn_config_t* windfcn_conf, char* strval);

/**
 * @brief Read the input as an audio file and place it into a new buffer.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param x Pointer to data buffer.
 * @return Success or failure.
 */
int read_audio_file_input(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double** x);

/**
 * @brief Open the audio file.
 *
 * @param file Pointer to SNDFILE pointer.
 * @param sf_info SF_INFO type from libsndfile.
 * @param ibuff Input buffer of size MAX_STR 
 * @return Success or failure.
 */
int open_audio_file(SNDFILE** file, SF_INFO* sf_info, char* ibuff);

/**
 * @brief Get the data from the audio file.
 *
 * @param file SNDFILE pointer.
 * @param sf_info SF_INFO type from libsndfile.
 * @param x Pointer to data buffer.
 * @return Success or failure.
 */
int get_audio_file_data(SNDFILE* file, SF_INFO* sf_info, double** x);

/**
 * @brief Output some info about the inputted audio file. 
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param sf_info SF_INFO pointer.
 * @return Success or failure.
 */
int show_input_audio_file_info(windfcn_config_t* windfcn_conf, SF_INFO* sf_info);

/**
 * @brief Get the SNDFILE major format string. Same as descriptions given in the documentation.
 *
 * @param sf_info Pointer to SF_INFO variable containing file information.
 * @return Major format string
 */
const char* get_sndfile_major_format(SF_INFO* sf_info);

/**
 * @brief Get the SNDFILE subtype string. Same as subtypes given in the documentation.
 *
 * @param sf_info Pointer to SF_INFO variable containing file information.
 * @return Subtype string.
 */
const char* get_sndfile_subtype(SF_INFO* sf_info);

/**
 * @brief Check the string if is in CSV format.
 *
 * @param ibuff Input buffer.
 * @return Success or failure.
 */
int check_csv_string(char* ibuff);

/**
 * @brief Check the extension in the input buffer if it can be read like a CSV.
 *
 * @param ibuff Input buffer.
 * @return Success or failure.
 */
int check_csv_extension(char* ibuff);

/**
 * @brief Read the input as a CSV file or CSV string.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param x Pointer to data buffer.
 * @return Success or failure.
 */
int read_csv_string_file_input(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double** x);

/**
 * @brief Open the input file as a CSV file. If the function fails it means it's a CSV string.
 *
 * @param file Pointer to FILE pointer.
 * @param ibuff Input buffer.
 * @return Success or failure.
 */
int open_csv_file(FILE** file, char* ibuff);

/**
 * @brief Read the data from the CSV file.
 *
 * @param file FILE pointer.
 * @param data_string Pointer to a string buffer.
 * @return Success or failure.
 */
int read_csv_file_data(FILE* file, char** data_string);

/**
 * @brief Get the data from a CSV string and store it in a buffer.
 *
 * @param data_string String containing the data.
 * @param x Pointer to buffer to store the data.
 * @param detected_samples Variable to store the detected samples in the string.
 * @return Success or failure.
 */
int get_data_from_string(char* data_string, double** x, size_t* detected_samples);

/**
 * @brief Output some info about the input.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @return Success or failure.
 */
int show_input_csv_info(windfcn_config_t* windfcn_conf);

/**
 * @brief Select the windowing functions based on the input string.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param strval Option value.
 * @return Success or failure.
 */
int select_windowing(windfcn_config_t* windfcn_conf, char* strval);

/**
 * @brief Rectangular window function.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param x Data buffer.
 */
void window_rectangular(windfcn_config_t* windfcn_conf, double* x);

/**
 * @brief Hann window function.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param x Data buffer.
 */
void window_hann(windfcn_config_t* windfcn_conf, double* x);

/**
 * @brief Hamming window function.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param x Data buffer.
 */
void window_hamming(windfcn_config_t* windfcn_conf, double* x);

/**
 * @brief Blackman window function.
 *
 * @param windfcn_conf WindFcn Config struct.
 * @param x Data buffer.
 */
void window_blackman(windfcn_config_t* windfcn_conf, double* x);

/**
 * @brief Get a date and time string in HHMMSSddmmyy format.
 *
 * @return Date/time string.
 */
char* get_datetime_string();

/**
 * @brief Get the extension from the input file name.
 *
 * @param ifile_name Input file name to the function. 
 * @return Blank string or extension.
 */
char* get_extension(char* ifile_name);

/**
 * @brief Generate the output file name based on the input flag and the input file name.
 *
 * @param ofile Output file name.
 * @param ifile Input file name.
 * @param input_flag Input flag to distinguish between CSV file and string.
 */
void generate_file_name(char* ofile, char* ifile, uint8_t input_flag);

/**
 * @brief Set the precision to output values in.
 *
 * @param format Format string to be used in printf().
 * @param precision Precision amount.
 */
void set_precision_format(char format[9], uint8_t precision);

/**
 * @brief Output result to stdout.
 *
 * @param windfcn_conf WindFcn config struct.
 * @param sf_info Input file SF_INFO struct. Unused in this function.
 * @param x Data buffer.
 * @return Success or failure.
 */
int output_stdout(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double* x);

/**
 * @brief Output result to stdout as CSVs.
 *
 * @param windfcn_conf WindFcn config struct.
 * @param sf_info Input file SF_INFO struct. Unused in this function.
 * @param x Data buffer.
 * @return Success or failure.
 */
int output_stdout_csv(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double* x);

/**
 * @brief Output result to a file as a column.
 *
 * @param windfcn_conf WindFcn config struct.
 * @param sf_info Input file SF_INFO struct. Unused in this function.
 * @param x Data buffer.
 * @return Success or failure.
 */
int output_file_columns(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double* x);

/**
 * @brief Output result to a CSV file.
 *
 * @param windfcn_conf WindFcn config struct.
 * @param sf_info Input file SF_INFO struct. Unused in this function.
 * @param x Data buffer.
 * @return Success or failure.
 */
int output_file_csv(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double* x);

/**
 * @brief Output result as an audio file.
 *
 * @param windfcn_conf WindFcn config struct.
 * @param sf_info Input file SF_INFO struct.
 * @param x Data buffer.
 * @return Success or failure.
 */
int output_file_audio(windfcn_config_t* windfcn_conf, SF_INFO* sf_info, double* x);

/**
 * @brief Output the '--help' option.
 * @return Success or failure.
 */
int output_help();

