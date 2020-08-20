/*************************************************************************
	> File Name: at24c02_test.c
	> Author: izobs
	> Mail: ivincentlin@gmail.com
	> Created Time: 2013???7???7???星期???16???0???2???
 ************************************************************************/

#include <stdio.h>
#include <linux/types.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
#include <getopt.h>
#include <string.h>

void colored_print(char* color,char*Msg)
{
	char logbuff[2000];
	char* code;
	if (strcmp(color,"red")==0)
	{
		code="0;31";
	}
	else if (strcmp(color,"green")==0)
	{
		code="0;32";
	}
	else if (strcmp(color,"yellow")==0)
	{
		code="0;33";
	}
	else if (strcmp(color,"blue" )==0)
	{
		code="0;34";
	}
	else if (strcmp(color,"purple" )==0)
	{
		code="0;35";
	}
	printf ("\033[%sm%s\033[0m",code,Msg);
}

int CharToInt(char hex)
{
    if (hex>='0' && hex <='9')
        return hex - '0';
    if (hex>='A' && hex <= 'F')
        return hex-'A'+10;
    if(hex>='a' && hex <= 'f')
        return hex-'a'+10;
    return -1;
}

int StringToInt(char *hex)
{
	if((strlen(hex)>=3)&& strncmp(hex,"0x",2)==0) hex +=2;

	if(strlen(hex)==1){
		return CharToInt(hex[0]);
	}
	if(strlen(hex)==2){
		 return CharToInt(hex[0]) * 16 + CharToInt(hex[1]);
	}

    return 0;
}


void block_test(int fd)
{
	int i;
	unsigned char value[512];

	printf("write:");
	for(i=0;i<512;i++)
	{
		if(i%16==0){
			printf("\n");
		}
		value[i]=i%256;
		printf("%02x ",value[i]);

	}
	printf("\n");
	fflush(stdout);


	write(fd,value,512);
	//clear
	for(i = 0;i < 512;i++)
	{
		//printf("app:write reg[%d] data:%x to at24c02\n",i,value[i]);
		value[i] = 0x00;
	}
	sleep(1);

	i=0;
	lseek(fd, 0, SEEK_SET);
	read(fd,value,512);

	printf("\nread:");
	for(i = 0; i < 512; i++)
	{
		if(i%16==0){
			printf("\n");
		}
		//printf("app:read reg[%03d] data:%x from at24c02\n",i,value[i]);
		printf("%02x ",value[i]);

	}
	printf("\n");
	fflush(stdout);
}

int string2arr(const char* src, unsigned char* pvalue,int len){
	char* pToken = NULL;
	char* pSavePtr = NULL;
	int cnt=0;
	char* p=malloc(strlen(src));
	memcpy(p,src,strlen(src));
	pToken = strtok_r(p, " ", &pSavePtr);
	while(pToken!=NULL){
		if(cnt >= len) break;
		pvalue[cnt++] = StringToInt(pToken);//atoi(pToken);
		pToken = strtok_r(NULL," ",&pSavePtr);
	}

	return cnt;
}

void format_show(int addr,const unsigned char* pvalue,int len){
	int i;
	for(i=0; i <len; ++i ){
		if(i%16 ==0) printf("\n0x%02x:",addr+i);
		printf("%02x ",pvalue[i]);

	}
	printf("\n");

}

void print_usage (FILE *stream, int exit_code)
{
	fprintf(stream, "Usage: option [ dev... ] \n");
	fprintf(stream,
			"\t-h  --help			:Display this usage information.\n"
			"\t-l  --lseek offset		:Setting Address Offset(0-511) for read/write\n"
			"\t-b  --block			:Write and read 512 bytes for testing\n"
			"\t-r  --read length 		:Read N(N=length 1-512) byte from eeprom\n"
			"\t		 		eg: -r 20\n"
			"\t-w  --write value   		:Write data to eeprom\n"
			"\t				eg: -w \"00 01 02 03 04\"\n" );
	exit(exit_code);
}
int main(int argc,char *argv[])
{
    int i,fd;
    unsigned char value[512]; /*驱动buffer的最大值为512*/
	int next_option;
	int f_lseek=0;//偏移
	int f_rw=-1;// 0读取???写入
	int f_rw_len=0;
	int f_rw_block=0;
	const char *const short_options = "hl:w:br:";
	const struct option long_options[] = {
		{ "help",   0, NULL, 'h'},
		{ "lseek", 1, NULL, 'l'},
		{ "write", 1, NULL, 'w'},
		{ "block", 0, NULL, 'b'},
		{ "read", 1, NULL, 'r'},
		{ NULL,     0, NULL, 0  }
	};


	if (argc < 2) {
		print_usage (stdout, 0);
		exit(0);
	}
	while (1) {
		next_option = getopt_long (argc, argv, short_options, long_options, NULL);
		//printf("-next_option=%c\n",next_option);
		if (next_option < 0)
			break;
		switch (next_option) {
			case 'h':
				print_usage (stdout, 0);
				break;
			case 'l':
				f_lseek = atoi(optarg);
				if((f_lseek<0)||(f_lseek>511))
				{
					colored_print( "red", "offset must in (0-511)\n");
					print_usage (stdout, 0);
					exit(0);
				}
				if(f_rw_len+f_lseek>512)
				{
					colored_print( "red", "length + offset must in (1-512)\n");
					print_usage (stdout, 0);
					exit(0);
				}
				break;
			case 'r':
				f_rw = 0;
				f_rw_len = atoi(optarg);
				if((f_rw_len <1)||(f_rw_len+f_lseek>512))
				{
					colored_print( "red", "length + offset must in (1-512)\n");
					print_usage (stdout, 0);
					exit(0);
				}
				break;
			case 'w':
				f_rw =1;
				//f_rw_data = StringToInt(optarg);
				f_rw_len = string2arr(optarg,value,512);
				break;
			case 'b':
				f_rw_block =1;
				break;
			case '?':
				print_usage (stderr, 1);
				break;
			default:
				abort ();
		}
	}

	//printf("f_lseek=%02x\nf_rw=%s\n ",f_lseek,f_rw==0?"read":"write");


    fd = open("/dev/at24c04",O_RDWR);
    if(fd < 0)
    {
        colored_print( "red", "app:open at24c04 device failed\n");
        exit(EXIT_FAILURE);
    }

	lseek(fd, f_lseek, SEEK_SET);

	//test a block
	if(f_rw_block)
	{
		block_test(fd);
	}

	if(f_rw==1)
	{
		// write data to eeprom
		printf("write:");
		format_show(f_lseek,value,f_rw_len);
		write(fd,value,f_rw_len);
	}
	else if(f_rw==0)
	{
		// read data from eeprom
		printf("read:");
		read(fd,value,f_rw_len);
		format_show(f_lseek,value,f_rw_len);
	}

    close(fd);
    return 0;
}

