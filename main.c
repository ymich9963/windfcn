#include "windfcn.h"

// TODO: Instead of doing this here maybe do it after the file is read?

int main(int argc, char** argv) 
{
    windfcn_config_t windfcn_conf;  /* Tool config */
    double* x = NULL;               /* Data buffer */
    SF_INFO sf_info;                /* Sound file info */ 

    /* Initialise */
    memset(&sf_info, 0, sizeof(SF_INFO));

    /* Set default values */
    set_defaults(&windfcn_conf);

    /* Get the user options */
    CHECK_ERR(get_options(argc, argv, &windfcn_conf));

    /* Read input and populate data buffer */
    CHECK_ERR(windfcn_conf.inp(&windfcn_conf, &sf_info, &x));

    /* Apply window function */
    windfcn_conf.window(&windfcn_conf, x);

    /* Generate the output file name */
    generate_file_name(windfcn_conf.ofile, windfcn_conf.ibuff, windfcn_conf.input_flag);

    /* Output data */
    CHECK_ERR(windfcn_conf.outp(&windfcn_conf, &sf_info, x));

    return 0;
}
