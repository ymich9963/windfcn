#include "windfcn.h"

void set_defaults(windfcn_config_t* restrict windfcn_conf)
{
    memset(windfcn_conf->ofile, '\0', MAX_STR);

    windfcn_conf->total_samples = 0;
    windfcn_conf->channels         = 1;
    windfcn_conf->precision        = 6;

    windfcn_conf->info_flag    = 0;
    windfcn_conf->input_flag   = 0;
    windfcn_conf->quiet_flag   = 0;

    windfcn_conf->inp     = NULL;
    windfcn_conf->window  = &window_rectangular;
    windfcn_conf->outp    = NULL;
}

int get_options(int argc, char** restrict argv, windfcn_config_t* restrict windfcn_conf)
{
    int dval = 0;

    if (argc == 1) {
        fprintf(stdout, WELCOME_STR);

        return 1;
    }

    if (argc == 2) {
        if (!(strcmp("--version", argv[1]))) {
            fprintf(stdout, VERSION_STR);

            return 1;
        }

        if (!(strcmp("--help", argv[1]))) {
            output_help();

            return 1;
        }
    }

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-' && argv[i - 1][0] != '-') {
            CHECK_STR_LEN(argv[i]);
            strcpy(windfcn_conf->ibuff, argv[i]);
            CHECK_RET(read_input(windfcn_conf));
            continue;
        }

        if (!(strcmp("-i", argv[i]))) {
            CHECK_STR_LEN(argv[i + 1]);
            strcpy(windfcn_conf->ibuff, argv[i + 1]);
            CHECK_RET(read_input(windfcn_conf));
            i++;
            continue;
        }

        if (!(strcmp("--input-audio", argv[i]))) {
            CHECK_STR_LEN(argv[i + 1]);
            strcpy(windfcn_conf->ibuff, argv[i + 1]);
            windfcn_conf->inp = &read_audio_file_input;
            windfcn_conf->outp = &output_file_audio;
            i++;
            continue;
        }

        if (!(strcmp("--input-csv", argv[i]))) {
            CHECK_STR_LEN(argv[i + 1]);
            strcpy(windfcn_conf->ibuff, argv[i + 1]);
            windfcn_conf->inp = &read_csv_string_file_input;
            i++;
            continue;
        }

        if (!(strcmp("-w", argv[i])) || !(strcmp("--window", argv[i]))) {
            CHECK_STR_LEN(argv[i + 1]);
            CHECK_RET(select_windowing(windfcn_conf, argv[i + 1]));
            i++;
            continue;
        }


        if (!(strcmp("-o", argv[i])) || !(strcmp("--output", argv[i]))) {
            CHECK_STR_LEN(argv[i + 1]);
            strcpy(windfcn_conf->ofile, argv[i + 1]);
            i++;
            continue;
        }

        if (!(strcmp("-f", argv[i])) || !(strcmp("--output-format", argv[i]))) {
            CHECK_STR_LEN(argv[i + 1]);
            CHECK_RET(select_output_format(windfcn_conf, argv[i + 1]));
            i++;
            continue;
        }

        if (!(strcmp("-p", argv[i])) || !(strcmp("--precision", argv[i]))) {
            CHECK_RES(sscanf(argv[i + 1], "%d", &dval));
            windfcn_conf->precision = dval;
            i++;
            continue;
        }

        if (!(strcmp("--info", argv[i]))) {
            windfcn_conf->info_flag = 1;
            continue;
        }

        if (!(strcmp("-q", argv[i])) || !(strcmp("--quiet", argv[i]))) {
            windfcn_conf->quiet_flag = 1; 
            continue;
        }

        fprintf(stderr, "\nNo such option '%s'. Please check inputs.\n\n", argv[i]);

        return 1;
    }

    return 0;
}

int select_output_format(windfcn_config_t* restrict windfcn_conf, char* restrict strval)
{
    windfcn_conf->outp = NULL;

    if(!(strcmp("stdout", strval))) {
        windfcn_conf->outp = &output_stdout; 
    }
    if(!(strcmp("stdout-csv", strval))) {
        windfcn_conf->outp = &output_stdout_csv; 
    }
    if(!(strcmp("columns", strval))) {
        windfcn_conf->outp = &output_file_columns; 
    }
    if(!(strcmp("csv", strval))) {
        windfcn_conf->outp = &output_file_csv; 
    }
    if(!(strcmp("audio", strval))) {
        windfcn_conf->outp = &output_file_audio; 
    }

    if (!windfcn_conf->outp){
        fprintf(stderr, "\nOutput format '%s' not available.\n", strval);

        return 1;
    }

    return 0;
}

int read_input(windfcn_config_t* restrict windfcn_conf)
{
    SNDFILE* file;          // Pointer to the input audio file
    SF_INFO sf_info;        // Input audio file info

    /* Initialise the struct */
    memset(&sf_info, 0, sizeof(SF_INFO));

    /* Check to see if it can be opened as a file */
    file = sf_open(windfcn_conf->ibuff, SFM_READ, &sf_info);
    if (file) {
        windfcn_conf->inp = &read_audio_file_input;
        windfcn_conf->outp = &output_file_audio;
    } else if (!(check_csv_extension(windfcn_conf->ibuff))) {
        windfcn_conf->inp = &read_csv_string_file_input;
        windfcn_conf->outp = &output_file_csv;
    } else if (!(check_csv_string(windfcn_conf->ibuff))) {
        windfcn_conf->inp = &read_csv_string_file_input;
        windfcn_conf->outp = &output_stdout;
    } else {
        fprintf(stderr, "\nInput is not an audio file or a CSV file/string.\n");
        return 1;
    }

    sf_close(file);
    return 0;
}

int read_audio_file_input(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double** restrict x)
{
    SNDFILE* file = NULL;          // Pointer to the input audio file

    /* Open the input file */
    CHECK_ERR(open_audio_file(&file, sf_info, windfcn_conf->ibuff));

    /* Read the input audio file */
    CHECK_ERR(get_audio_file_data(file, sf_info, x));

    windfcn_conf->total_samples = sf_info->frames;
    windfcn_conf->channels = sf_info->channels;

    /* Output info on the inputted file */
    show_input_audio_file_info(windfcn_conf, sf_info);

    sf_close(file);
    return 0;
}

int open_audio_file(SNDFILE** restrict file, SF_INFO* restrict sf_info, char* restrict ibuff)
{
    *file = sf_open(ibuff, SFM_READ, sf_info);
    if(!(*file)) {
        fprintf(stderr, "%s\n", sf_strerror(*file));

        return 1;
    }

    return 0;
}

int get_audio_file_data(SNDFILE* restrict file, SF_INFO* restrict sf_info, double** restrict x)
{
    /* Get audio file data size */
    *x = calloc(sf_info->frames * sf_info->channels, sizeof(double));

    /* Read data and place into buffer */
    sf_count_t sf_count = sf_readf_double(file, *x, sf_info->frames);

    /* Check */
    if (sf_count != sf_info->frames) {
        fprintf(stderr, "\nRead count not equal to requested frames, %lld != %lld.\n", sf_count, sf_info->frames);

        return 1;
    }

    return 0;
}

int show_input_audio_file_info(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info)
{
    if (windfcn_conf->info_flag && !windfcn_conf->quiet_flag) {
        fprintf(stdout, "\n--INFO--\n");
        fprintf(stdout, "File Name: %s\n", windfcn_conf->ibuff);
        fprintf(stdout, "Sample Rate: %d\n", sf_info->samplerate);
        fprintf(stdout, "Samples: %lld\n", sf_info->frames);
        fprintf(stdout, "Channels: %d\n", sf_info->channels);
        fprintf(stdout, "Format: %s\n", get_sndfile_major_format(sf_info));
        fprintf(stdout, "Subtype: %s\n", get_sndfile_subtype(sf_info));
        fprintf(stdout, "---\n\n");
    }

    return 0;
}

const char* get_sndfile_major_format(SF_INFO* restrict sf_info)
{
    SF_FORMAT_INFO format_info ;
    int k, count;
    const uint32_t format_mask = 0x00FF0000;
    const uint32_t major_format = sf_info->format & format_mask;

    sf_command(NULL, SFC_GET_FORMAT_MAJOR_COUNT, &count, sizeof (int));

    for (k = 0 ; k < count ; k++) {
        format_info.format = k;
        sf_command(NULL, SFC_GET_FORMAT_MAJOR, &format_info, sizeof(format_info));
        if (major_format == format_info.format) {
            return format_info.name;
        }
    }

    return "N/A";
}

const char* get_sndfile_subtype(SF_INFO* restrict sf_info)
{
    SF_FORMAT_INFO format_info ;
    int k, count;
    const uint16_t subtype_mask = 0x00FF;
    const uint16_t subtype = sf_info->format & subtype_mask;

    sf_command(NULL, SFC_GET_FORMAT_SUBTYPE_COUNT, &count, sizeof (int));

    for (k = 0 ; k < count ; k++) {
        format_info.format = k;
        sf_command(NULL, SFC_GET_FORMAT_SUBTYPE, &format_info, sizeof(format_info));
        if (subtype == format_info.format) {
            return format_info.name;
        }
    }

    return "N/A";
}

int check_csv_string(char* restrict ibuff)
{
    /* Make a copy of the string to get the number of data points  */
    char* data_string_copy = calloc(strlen(ibuff), sizeof(char)); 
    strcpy(data_string_copy, ibuff);

    /* Get the number of data points */
    size_t samples = 0;
    char* token = strtok(data_string_copy, ",");
    while (token != NULL) {
        samples++;
        token = strtok(NULL, ",");
    }

    free(data_string_copy);

    if (samples > 1) {
        return 0;
    } else {
        return 1;
    }
}

int check_csv_extension(char* restrict ibuff)
{
    const int supported_csv_ext_num = 2;
    char* supported_csv_ext[] = {".csv", ".txt"};
    uint8_t supported_flag = 0;
    int ifile_name_length = strlen(ibuff);

    char* ibuff_ext = calloc(ifile_name_length, sizeof(char));
    memset(ibuff_ext, '\0', ifile_name_length);

    /* Start from 1 to skip any './' */
    for (int i = 1; i < ifile_name_length; i++) {
        if (ibuff[i] == '.') {
            for (int c = i, j = 0; c < ifile_name_length; c++, j++) {
                ibuff_ext[j] = ibuff[c];
            }
            break;
        }
    }

    for (int i = 0; i < supported_csv_ext_num; i++) {
        if (!strcmp(supported_csv_ext[i], ibuff_ext)) {
            supported_flag = 1;
        }
    }

    free(ibuff_ext);

    if (!supported_flag) {
        return 1;
    }

    return 0;
}

int read_csv_string_file_input(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double** restrict x)
{
    FILE* file = NULL;          // Pointer to the input audio file
    char* data_string = NULL;   // Input data from file

    /* Try to open and read input file, if not then it's considered a data string */
    if (!(open_csv_file(&file, windfcn_conf->ibuff))) {
        CHECK_ERR(read_csv_file_data(file, &data_string));
        windfcn_conf->input_flag = 0;
    } else {
        data_string = calloc(strlen(windfcn_conf->ibuff) + 1, sizeof(char)); 
        strcpy(data_string, windfcn_conf->ibuff);
        windfcn_conf->input_flag = 1;
    }

    get_data_from_string(data_string, x, &windfcn_conf->total_samples);

    /* Output info on the inputted file */
    show_input_csv_info(windfcn_conf);

    free(data_string);
    fclose(file);
    return 0;
}

int open_csv_file(FILE** restrict file, char* restrict ibuff)
{
    *file = fopen(ibuff, "r");
    if(!(*file)) {

        return 1;
    }

    return 0;
}

int read_csv_file_data(FILE* restrict file, char** restrict data_string)
{
    /* Go to the end of the file to find the size needed to store the data */
    fseek(file, 0, SEEK_END);

    long pos = ftell(file);

    /* Put the file position indicator back to the start */
    long ret = fseek(file, 0, SEEK_SET);
    if (ret == -1L || pos < 0) {
        fprintf(stderr, "Error when trying to read CSV file data.\n");

        return 1;
    }

    /* Allocate the file size */
    *data_string = calloc(pos + 1, sizeof(char));

    /* Read the file data and place into string variable */
    fgets(*data_string, pos + 1, file);

    return 0;
}

int get_data_from_string(char* restrict data_string, double** restrict x, size_t* restrict detected_samples)
{
    /* Make a copy of the string to get the number of data points  */
    char* data_string_copy = malloc(sizeof(char) * strlen(data_string)); 
    strcpy(data_string_copy, data_string);

    /* Get the number of data points */
    size_t samples = 0;
    char* token = strtok(data_string_copy, ",");
    while (token != NULL) {
        samples++;
        token = strtok(NULL, ",");
    }

    /* Allocate the size of the array based on the data points */
    *x = calloc(samples, sizeof(double));

    /* Retrieve the data */
    size_t i = 0;
    double lfval = 0.0f;
    token = strtok(data_string, ",");
    while (token != NULL && i < samples) {
        sscanf(token, "%lf", &lfval);
        (*x)[i] = lfval;
        token = strtok(NULL, ",");
        i++;
    }

    *detected_samples = samples;
    free(data_string_copy);

    return 0;
}

int show_input_csv_info(windfcn_config_t* restrict windfcn_conf)
{
    if (windfcn_conf->info_flag && !windfcn_conf->quiet_flag) {
        fprintf(stdout, "\n--INFO--\n");
        fprintf(stdout, !windfcn_conf->input_flag ? "File Name: %s\n" : "Input String: %s\n", windfcn_conf->ibuff);
        fprintf(stdout, "Samples: %lld\n", windfcn_conf->total_samples);
        fprintf(stdout, !windfcn_conf->input_flag ? "Format: CSV File\n" : "Format: CSV String\n");
        fprintf(stdout, "--------\n");
    }

    return 0;
}

int select_windowing(windfcn_config_t* restrict windfcn_conf, char* restrict strval)
{
    windfcn_conf->window = NULL;

    if (!(strcmp("rectangular", strval))) {
        windfcn_conf->window = &window_rectangular;
    }
    if (!(strcmp("hann", strval))) {
        windfcn_conf->window = &window_hann;
    }
    if (!(strcmp("hamming", strval))) {
        windfcn_conf->window = &window_hamming;
    }
    if (!(strcmp("blackman", strval))) {
        windfcn_conf->window = &window_blackman;
    } 

    if (!windfcn_conf->window){
        fprintf(stderr, "\nWindowing function '%s' not implemented. Exiting...\n\n", strval);

        return 1;
    }

    return 0;
}

void window_rectangular(windfcn_config_t* restrict windfcn_conf, double* restrict x)
{
    /* Do nothing to simulate a rectangualr window of w[n] = 1 */
    STATUS(windfcn_conf->quiet_flag, "Used a rectangular window.\n");
}

void window_hann(windfcn_config_t* restrict windfcn_conf, double* restrict x)
{
    for (uint8_t c = 0; c < windfcn_conf->channels; c++) {
        for (size_t n = 0; n < windfcn_conf->total_samples; n++) {
            x[n + c] *= 0.5 - (0.5 * cos((2 * M_PI * n)/(windfcn_conf->total_samples - 1)));
        }
    }
    STATUS(windfcn_conf->quiet_flag, "Used a Hann window.\n");
}

void window_hamming(windfcn_config_t* restrict windfcn_conf, double* restrict x)
{
    for (uint8_t c = 0; c < windfcn_conf->channels; c++) {
        for (size_t n = 0; n < windfcn_conf->total_samples; n++) {
            x[n + c] *= 0.54 - (0.46 * cos((2 * M_PI * n)/(windfcn_conf->total_samples - 1)));
        }
    }
    STATUS(windfcn_conf->quiet_flag, "Used a Hamming window.\n");
}

void window_blackman(windfcn_config_t* restrict windfcn_conf, double* restrict x)
{
    for (uint8_t c = 0; c < windfcn_conf->channels; c++) {
        for (size_t n = 0; n < windfcn_conf->total_samples; n++) {
            x[n + c] *= 0.42 - (0.5 * cos((2 * M_PI * n)/(windfcn_conf->total_samples - 1))) + (0.08 * cos((4 * M_PI * n)/(windfcn_conf->total_samples- 1)));
        }
    }
    STATUS(windfcn_conf->quiet_flag, "Used a Blackman window.\n");
}

char* get_datetime_string()
{
    time_t time_since_epoch = time(NULL);
    struct tm* tm = localtime(&time_since_epoch);
    static char s[13];
    strftime(s, sizeof(s), "%d%m%y%H%M%S", tm);

    return s;
}

char* get_extension(char* restrict ifile_name)
{
    uint8_t extension_len = 0;
    uint8_t extension_found = 0;
    char* extension = NULL;

    /* Remove the path specifier */
    if (ifile_name[0] == '.' && ifile_name[1] == '\\') {
        memmove(ifile_name, ifile_name + 2, MAX_STR - 2);
    }

    const uint16_t ifile_name_length = strlen(ifile_name);

    for (uint16_t i = 0; i < ifile_name_length; i++) {
        if (ifile_name[i] == '.') {
            extension_found = 1;
        }
        if (extension_found && ifile_name[i] != '\0') {
            extension_len++;
        }
    }
    extension_found = 0;

    extension = calloc(sizeof(char), extension_len);
    for (uint16_t i = 0; i < ifile_name_length; i++) {
        if (ifile_name[i] == '.') {
            extension_found = 1;
        }
        if (extension_found && ifile_name[i] != '\0') {
            extension[i - (ifile_name_length - extension_len)] = ifile_name[i];
        }
    }

    if (strlen(extension) < 1) {

        return "\0";
    }

    return extension;
}

void generate_file_name(char* restrict ofile, char* restrict ibuff, uint8_t input_flag)
{
    if (ofile[0] != '\0' ) {

        return;
    }

    char* extension = get_extension(ibuff);
    if (!(input_flag)) {
        char ifile_no_extension[MIN_STR];

        /* Remove the extension in the input file name */
        strncpy(ifile_no_extension, ibuff, strlen(ibuff) - strlen(extension));

        /* Fix an issue when the copied string is not terminated correctly */
        ifile_no_extension[strlen(ibuff) - strlen(extension)] = '\0';

        sprintf(ofile, "windfcn-%s-%s%s", ifile_no_extension, get_datetime_string(), extension); 
    } else {
        sprintf(ofile, "windfcn-stringcsv-%s%s", get_datetime_string(), extension); 
    }
}

int output_file_audio(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double* restrict x)
{
    SNDFILE* sndfile = sf_open(windfcn_conf->ofile, SFM_WRITE, sf_info);
    if(!(sndfile)) {
        fprintf(stderr, "%s\n", sf_strerror(sndfile));

        return 1;
    }

    sf_write_double(sndfile, x, windfcn_conf->total_samples);

    sf_close(sndfile);
    printf("Saved result to '%s'.\n", windfcn_conf->ofile);
    return 0;
}

void set_precision_format(char format[9], uint8_t precision)
{
    sprintf(format, "%%.%dlf", precision);
}

int output_stdout(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double* restrict x)
{
    FILE * file = stdout;
    if (!windfcn_conf->quiet_flag) {
        fprintf(file, "\n");
    }

    set_precision_format(windfcn_conf->format, windfcn_conf->precision);
    for (size_t i = 0; i < windfcn_conf->total_samples; i++) {
        fprintf(file, "%lf", x[i]);
        fprintf(file, "\n");
    }

    return 0;
}

int output_stdout_csv(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double* restrict x)
{
    FILE * file = stdout;
    if (!windfcn_conf->quiet_flag) {
        fprintf(file, "\n");
    }

    set_precision_format(windfcn_conf->format, windfcn_conf->precision);
    for (size_t i = 0; i < windfcn_conf->total_samples - 1; i++) {
        fprintf(file, windfcn_conf->format, x[i]);
        fprintf(file, ",");
    }
    fprintf(file, windfcn_conf->format, x[windfcn_conf->total_samples]);
    fprintf(file, "\n");

    return 0;
}

int output_file_columns(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double* restrict x)
{
    FILE* file = fopen(windfcn_conf->ofile, "w");
    if(!(file)) {
        fprintf(stderr, "\nError, unable to open output file.\n\n");

        return 1;
    };

    set_precision_format(windfcn_conf->format, windfcn_conf->precision);
    for (size_t i = 0; i < windfcn_conf->total_samples; i++) {
        fprintf(file, windfcn_conf->format, x[i]);
        fprintf(file, "\n");
    }

    if (!windfcn_conf->quiet_flag) {
        printf("Outputted data to '%s'.\n", windfcn_conf->ofile);
    }

    fclose(file);
    return 0;
}

int output_file_csv(windfcn_config_t* restrict windfcn_conf, SF_INFO* restrict sf_info, double* restrict x)
{
    FILE* file = fopen(windfcn_conf->ofile, "w");
    if(!(file)) {
        fprintf(stderr, "\nError, unable to open output file.\n\n");

        return 1;
    };

    set_precision_format(windfcn_conf->format, windfcn_conf->precision);
    for (size_t i = 0; i < windfcn_conf->total_samples - 1; i++) {
        fprintf(file, windfcn_conf->format, x[i]);
        fprintf(file, ",");
    }
    fprintf(file, windfcn_conf->format, x[windfcn_conf->total_samples]);

    if (!windfcn_conf->quiet_flag) {
        printf("Outputted data to '%s'.\n", windfcn_conf->ofile);
    }

    fclose(file);
    return 0;
}

int output_help()
{
    printf( "\n"
            "Windowing Function (WindFcn) help page.\n\n"
            "Basic usage 'windfcn <Input audio file or CSV file or CSV string> [options]. For list of options see below.\n\n"
            "\t\t--info\t\t\t\t= Output to stdout some info about the input file.\n"
            "\t-i,\t--input <File/String>\t= Accepts audio files and CSV files or strings. Make sure to separate string with commas, e.g. 1,0,0,1. Use the options below if you want to specify but DFTT implements auto-detection.\n"
            "\t\t--input-audio\n"
            "\t\t--input-csv\n"
            "\t-o,\t--output <File Name>\t\t= Path or name of the output file.\n"
            "\t-f,\t--output-format <Format>\t= Format of the output file. Select between: 'audio', 'stdout', 'stdout-csv', 'columns', and 'csv'.\n"
            "\t-p,\t--precision <Number>\t\t= Decimal number to define how many decimal places to output.\n"
            "\t-q,\t--quiet\t\t\t\t= Silence all status messages to stdout. Overwrites '--info'.\n"
            "\n"
            );

    return 0;
}

