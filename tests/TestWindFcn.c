#include "unity/unity.h"
#include "unity/unity_internals.h"
#include "../windfcn.h"
#include <unistd.h>


void setUp() {}

void tearDown() {
    fflush(stdout);
}

void test_set_defaults() {
    windfcn_config_t windfcn_conf;

    set_defaults(&windfcn_conf);

    TEST_ASSERT_EQUAL_INT(0, windfcn_conf.info_flag);
    TEST_ASSERT_EQUAL_INT(6, windfcn_conf.precision);
}

void test_output_help() {
    TEST_ASSERT_EQUAL_INT(0, output_help());
}

void split(char* cmd, char** argv, int* argc) {
    char* token = strtok(cmd," "); 
    *argc = 0;
    while(token != NULL) {
        argv[*argc] = token; 
        token = strtok(NULL," "); 
        *argc = *argc + 1;
    }
}

void reset(char** argv, windfcn_config_t* windfcn_conf, int size) {
    for(int i = 0; i < size; i++) {
        argv[i] = "\0";
    }
}

void test_get_options() {
    windfcn_config_t windfcn_conf;
    int argc;
    char* argv[40];

    char cmd0[] = "first";
    split(cmd0, argv, &argc);
    TEST_ASSERT_EQUAL_INT(1, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);

    char cmd1[] = "first --version";
    split(cmd1, argv, &argc);
    TEST_ASSERT_EQUAL_INT(1, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);

    char cmd2[] = "first --help";
    split(cmd2, argv, &argc);
    TEST_ASSERT_EQUAL_INT(1, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);

    char cmd3[] = "first --test test";
    split(cmd3, argv, &argc);
    TEST_ASSERT_EQUAL_INT(1, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);

    char cmd4[] = "first test.wav --input-audio test.wav --input-csv 1,0,1,0 --output otest.txt --output-format csv --precision 1 --window rectangular --info --quiet";
    split(cmd4, argv, &argc);
    TEST_ASSERT_EQUAL_INT(0, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);

    char cmd5[] = "first -i test.wav -o otest.txt -f csv -p 1 -w rectangular -q";
    split(cmd5, argv, &argc);
    TEST_ASSERT_EQUAL_INT(0, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);

    char cmd6[] = "first 1,0,0,1";
    split(cmd6, argv, &argc);
    TEST_ASSERT_EQUAL_INT(0, get_options(argc, argv, &windfcn_conf));
    reset(argv, &windfcn_conf, argc);
}

void test_select_output_format() {
    windfcn_config_t windfcn_conf;

    TEST_ASSERT_EQUAL_INT(0, select_output_format(&windfcn_conf, "audio"));
    TEST_ASSERT_EQUAL_INT(0, select_output_format(&windfcn_conf, "stdout"));
    TEST_ASSERT_EQUAL_INT(0, select_output_format(&windfcn_conf, "stdout-csv"));
    TEST_ASSERT_EQUAL_INT(0, select_output_format(&windfcn_conf, "columns"));
    TEST_ASSERT_EQUAL_INT(0, select_output_format(&windfcn_conf, "csv"));
    TEST_ASSERT_EQUAL_INT(1, select_output_format(&windfcn_conf, "test"));
}

void test_read_input() {
    windfcn_config_t windfcn_conf = {
        .ibuff = "test.wav"
    };

    read_input(&windfcn_conf);
    TEST_ASSERT_EQUAL_PTR(read_audio_file_input, windfcn_conf.inp);

    strcpy(windfcn_conf.ibuff, "test.txt");
    read_input(&windfcn_conf);
    TEST_ASSERT_EQUAL_PTR(read_csv_string_file_input, windfcn_conf.inp);

    strcpy(windfcn_conf.ibuff, "1,0,0,1");
    read_input(&windfcn_conf);
    TEST_ASSERT_EQUAL_PTR(read_csv_string_file_input, windfcn_conf.inp);

    strcpy(windfcn_conf.ibuff, "test");
    TEST_ASSERT_EQUAL_INT(read_input(&windfcn_conf), 1);
}

void test_read_audio_file_input() {
    double* x;
    SF_INFO sf_info;
    windfcn_config_t windfcn_conf = {
        .ibuff = "test.wav",
        .info_flag = 1,
    };

    TEST_ASSERT_EQUAL_INT(0, read_audio_file_input(&windfcn_conf, &sf_info, &x));
    TEST_ASSERT_EQUAL_INT(48000, windfcn_conf.total_samples);
}

void test_open_audio_file() {
    SNDFILE* sndfile;
    SF_INFO sf_info;
    char ibuff[] = "test.wav";

    TEST_ASSERT_EQUAL_INT(0, open_audio_file(&sndfile, &sf_info, ibuff));

    ibuff[0] = 'b';
    TEST_ASSERT_EQUAL_INT(1, open_audio_file(&sndfile, &sf_info, ibuff));
}

void test_get_audio_file_data() {
    SNDFILE* sndfile;
    SF_INFO sf_info;
    char ibuff[] = "test.wav";
    double* x;

    open_audio_file(&sndfile, &sf_info, ibuff);

    TEST_ASSERT_EQUAL_INT(0, get_audio_file_data(sndfile, &sf_info, &x));

    open_audio_file(&sndfile, &sf_info, ibuff);

    sf_info.frames = 1e6;
    TEST_ASSERT_EQUAL_INT(1, get_audio_file_data(sndfile, &sf_info, &x));
}

void test_output_audio_file_info() {
    windfcn_config_t windfcn_conf = {
        .info_flag = 1,
        .quiet_flag = 0,
        .ibuff = "test.wav",
    };

    SF_INFO sf_info = {
        .frames = 1,
        .channels = 1,
        .format = SF_FORMAT_WAV | SF_FORMAT_PCM_S8,
    };

    TEST_ASSERT_EQUAL_INT(0, show_input_audio_file_info(&windfcn_conf, &sf_info));
}

void test_get_sndfile_major_format() {
    SF_INFO sf_info = {
        .format = SF_FORMAT_WAV | SF_FORMAT_PCM_S8,
    };

    TEST_ASSERT_EQUAL_STRING("WAV (Microsoft)", get_sndfile_major_format(&sf_info));

    sf_info.format = 0xFFFFFF;
    TEST_ASSERT_EQUAL_STRING("N/A", get_sndfile_major_format(&sf_info));
}

void test_get_sndfile_subtype() {
    SF_INFO sf_info = {
        .format = SF_FORMAT_WAV | SF_FORMAT_PCM_S8,
    };

    TEST_ASSERT_EQUAL_STRING("Signed 8 bit PCM", get_sndfile_subtype(&sf_info));

    sf_info.format = 0xFFFFFF;
    TEST_ASSERT_EQUAL_STRING("N/A", get_sndfile_subtype(&sf_info));
}

void test_check_csv_string() {
    TEST_ASSERT_EQUAL_INT(0, check_csv_string("1,0,0,1"));
    TEST_ASSERT_EQUAL_INT(1, check_csv_extension("1"));
    TEST_ASSERT_EQUAL_INT(1, check_csv_extension("text.exe"));
}

void test_check_csv_extension() {
    TEST_ASSERT_EQUAL_INT(0, check_csv_extension("text.csv"));
    TEST_ASSERT_EQUAL_INT(0, check_csv_extension("text.txt"));
    TEST_ASSERT_EQUAL_INT(1, check_csv_extension("text.exe"));
}

void test_read_csv_string_file_input() {
    double* x1;
    SF_INFO sf_info1;
    windfcn_config_t windfcn_conf1 = {
        .ibuff = "test.txt",
    }; 

    TEST_ASSERT_EQUAL_INT(0, read_csv_string_file_input(&windfcn_conf1, &sf_info1, &x1));
    TEST_ASSERT_EQUAL_INT(4, windfcn_conf1.total_samples);
    TEST_ASSERT_EQUAL_INT(1, x1[0]);
    TEST_ASSERT_EQUAL_INT(0, x1[1]);
    TEST_ASSERT_EQUAL_INT(0, x1[2]);
    TEST_ASSERT_EQUAL_INT(1, x1[3]);

    double* x2;
    SF_INFO sf_info2;
    windfcn_config_t windfcn_conf2 = {
        .ibuff = "1,0,0,1",
    }; 

    TEST_ASSERT_EQUAL_INT(0, read_csv_string_file_input(&windfcn_conf2, &sf_info2, &x2));
    TEST_ASSERT_EQUAL_INT(4, windfcn_conf2.total_samples);
    TEST_ASSERT_EQUAL_INT(1, x2[0]);
    TEST_ASSERT_EQUAL_INT(0, x2[1]);
    TEST_ASSERT_EQUAL_INT(0, x2[2]);
    TEST_ASSERT_EQUAL_INT(1, x2[3]);
}

void test_open_csv_file() {
    FILE* file;
    char ibuff[] = "test.txt";

    TEST_ASSERT_EQUAL_INT(0, open_csv_file(&file, ibuff));

    ibuff[0] = 'b';
    TEST_ASSERT_EQUAL_INT(1, open_csv_file(&file, ibuff));
}

void test_read_csv_file_data() {
    FILE* file;
    char ibuff[] = "test.txt";
    char* data_string;

    open_csv_file(&file, ibuff);

    TEST_ASSERT_EQUAL_INT(0, read_csv_file_data(file, &data_string));

    TEST_ASSERT_EQUAL_STRING("1,0,0,1", data_string);

    file = NULL;
    TEST_ASSERT_EQUAL_INT(1, read_csv_file_data(file, &data_string));

    free(data_string);
}

void test_get_data_from_string() {
    double* x;
    char data[] = "1,0,0,1";
    size_t total_samples;

    TEST_ASSERT_EQUAL_INT(0, get_data_from_string(data, &x, &total_samples));
    TEST_ASSERT_EQUAL_INT(4, total_samples);
    TEST_ASSERT_EQUAL_INT(1, x[0]);
    TEST_ASSERT_EQUAL_INT(0, x[1]);
    TEST_ASSERT_EQUAL_INT(0, x[2]);
    TEST_ASSERT_EQUAL_INT(1, x[3]);
}

void test_output_input_info() {
    windfcn_config_t windfcn_conf = {
        .info_flag = 1,
        .quiet_flag = 0,
        .ibuff = "test.txt",
        .total_samples = 4,
        .input_flag = 1,
    };

    TEST_ASSERT_EQUAL_INT(0, show_input_csv_info(&windfcn_conf));
}

void test_select_windowing() {
    windfcn_config_t windfcn_conf;

    TEST_ASSERT_EQUAL_INT(0, select_windowing(&windfcn_conf, "rectangular"));
    TEST_ASSERT_EQUAL_INT(0, select_windowing(&windfcn_conf, "hann"));
    TEST_ASSERT_EQUAL_INT(0, select_windowing(&windfcn_conf, "hamming"));
    TEST_ASSERT_EQUAL_INT(0, select_windowing(&windfcn_conf, "blackman"));
    TEST_ASSERT_EQUAL_INT(1, select_windowing(&windfcn_conf, "test"));
}

void test_windowing() {
    windfcn_config_t windfcn_conf = {
        .total_samples = 4,
        .quiet_flag = 1,
        .channels = 1,
    };

    double actual1[] = {1,1,1,1};
    double expected1[] = {1,1,1,1};
    window_rectangular(&windfcn_conf, actual1);
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        TEST_ASSERT_DOUBLE_WITHIN(1e-9,expected1[i], actual1[i]);
    }

    double actual2[] = {1,1,1,1};
    double expected2[] = {0,0.75,0.75,0};
    window_hann(&windfcn_conf, actual2);
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        TEST_ASSERT_DOUBLE_WITHIN(1e-9, expected2[i], actual2[i]);
    }

    double actual3[] = {1,1,1,1};
    double expected3[] = {0.08,0.77,0.77,0.08};
    window_hamming(&windfcn_conf, actual3);
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        TEST_ASSERT_DOUBLE_WITHIN(1e-9, expected3[i], actual3[i]);
    }

    double actual4[] = {1,1,1,1};
    double expected4[] = {-1.387778780781446e-17,0.63,0.63,-1.387778780781446e-17};
    window_blackman(&windfcn_conf, actual4);
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        TEST_ASSERT_DOUBLE_WITHIN(1e-9, expected4[i], actual4[i]);
    }
}

void test_set_precision_format() {
    char format[9];

    set_precision_format(format, 5);

    TEST_ASSERT_EQUAL_STRING("%.5lf", format);
}

void test_get_datetime_string() {
    TEST_ASSERT_EQUAL_INT(12, strlen(get_datetime_string()));
}

void test_get_extension() {
    
    TEST_ASSERT_EQUAL_STRING("\0", get_extension("test"));
    TEST_ASSERT_EQUAL_STRING(".wav", get_extension("test.wav"));

}

void test_generate_file_name() {
    char ofile[MAX_STR];
    char ifile[MIN_STR] = ".\\test.wav";

    memset(ofile, '\0', MAX_STR);
    generate_file_name(ofile, ifile, 0);
    TEST_ASSERT_EQUAL_INT(0, strncmp(ofile, "windfcn-test-", 10));
    TEST_ASSERT_EQUAL_INT(strlen("windfcn-test-ddmmyyHHMMSS.wav"), strlen(ofile));

    memset(ofile, '\0', MAX_STR);
    generate_file_name(ofile, ifile, 1);
    TEST_ASSERT_EQUAL_INT(0, strncmp(ofile, "windfcn-stringcsv-", 15));
    TEST_ASSERT_EQUAL_INT(strlen("windfcn-stringcsv-ddmmyyHHMMSS.wav"), strlen(ofile));

    strcpy(ofile, "test");
    generate_file_name(ofile, ifile, 0);
    TEST_ASSERT_EQUAL_STRING("test", ofile);
}

void test_output_stdout() {
    windfcn_config_t windfcn_conf = {
        .quiet_flag = 0,
        .total_samples = 4,
        .format = "%.5lf",
    };
    double* x = malloc(windfcn_conf.total_samples * sizeof(double));

    /* Initialise X */
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        x[i] = i;
    }

    TEST_ASSERT_EQUAL_INT(0, output_stdout(&windfcn_conf, NULL, x));

    free(x);
}

void test_output_stdout_csv() {
    windfcn_config_t windfcn_conf = {
        .quiet_flag = 0,
        .total_samples = 4,
        .format = "%.5lf",
    };
    double* x = malloc(windfcn_conf.total_samples * sizeof(double));

    /* Initialise X */
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        x[i] = i;
    }

    TEST_ASSERT_EQUAL_INT(0, output_stdout_csv(&windfcn_conf, NULL, x));

    free(x);
}

void test_output_file_columns() {
    windfcn_config_t windfcn_conf = {
        .quiet_flag = 0,
        .total_samples = 4,
        .format = "%.5lf",
        .ofile = "test-out-columns.txt"
    };
    double* x = malloc(windfcn_conf.total_samples * sizeof(double));

    /* Initialise X */
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        x[i] = i;
    }

    TEST_ASSERT_EQUAL_INT(0, output_file_columns(&windfcn_conf, NULL, x));

    strcpy(windfcn_conf.ofile, ".");
    TEST_ASSERT_EQUAL_INT(1, output_file_columns(&windfcn_conf, NULL, x));

    free(x);
}

void test_output_file_csv() {
    windfcn_config_t windfcn_conf = {
        .quiet_flag = 0,
        .total_samples = 4,
        .format = "%.5lf",
        .ofile = "test-out-columns.txt"
    };
    double* x = malloc(windfcn_conf.total_samples * sizeof(double));

    /* Initialise X */
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        x[i] = i;
    }

    TEST_ASSERT_EQUAL_INT(0, output_file_csv(&windfcn_conf, NULL, x));

    strcpy(windfcn_conf.ofile, ".");
    TEST_ASSERT_EQUAL_INT(1, output_file_csv(&windfcn_conf, NULL, x));

    free(x);
}

void test_output_file_audio() {
    windfcn_config_t windfcn_conf = {
        .quiet_flag = 0,
        .total_samples = 4,
        .ofile = "test-out-audio.wav"
    };
    double* x = malloc(windfcn_conf.total_samples * sizeof(double));

    SF_INFO sf_info;
    memset(&sf_info, 0, sizeof(SF_INFO));
    sf_open("test.wav", SFM_READ, &sf_info);

    /* Initialise X */
    for (int i = 0; i < windfcn_conf.total_samples; i++) {
        x[i] = i;
    }

    TEST_ASSERT_EQUAL_INT(0, output_file_audio(&windfcn_conf, &sf_info, x));

    strcpy(windfcn_conf.ofile, ".");
    TEST_ASSERT_EQUAL_INT(1, output_file_audio(&windfcn_conf, NULL, x));

    free(x);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_set_defaults);
    RUN_TEST(test_output_help);
    RUN_TEST(test_get_options);
    RUN_TEST(test_select_output_format);
    RUN_TEST(test_read_input);
    RUN_TEST(test_read_audio_file_input);
    RUN_TEST(test_open_audio_file);
    RUN_TEST(test_get_audio_file_data);
    RUN_TEST(test_output_audio_file_info);
    RUN_TEST(test_get_sndfile_major_format);
    RUN_TEST(test_get_sndfile_subtype);
    RUN_TEST(test_check_csv_string);
    RUN_TEST(test_check_csv_extension);
    RUN_TEST(test_read_csv_string_file_input);
    RUN_TEST(test_open_csv_file);
    RUN_TEST(test_read_csv_file_data);
    RUN_TEST(test_get_data_from_string);
    RUN_TEST(test_output_input_info);
    RUN_TEST(test_select_windowing);
    RUN_TEST(test_windowing);
    RUN_TEST(test_set_precision_format);
    RUN_TEST(test_get_datetime_string);
    RUN_TEST(test_get_extension);
    RUN_TEST(test_generate_file_name);
    RUN_TEST(test_output_stdout);
    RUN_TEST(test_output_stdout_csv);
    RUN_TEST(test_output_file_columns);
    RUN_TEST(test_output_file_csv);
    RUN_TEST(test_output_file_audio);

    return UNITY_END();
}
