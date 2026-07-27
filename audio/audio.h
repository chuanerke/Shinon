#ifndef AUD_H
#define AUD_H

void init_file(char *audio_file);
void uninit_data(void);

#if 0
Metadata *get_metadata(void); 
#endif

float get_length(void);
float get_cursor(void);

#endif