#include <stdio.h>
#include <linux/types.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <fcntl.h>
#include <getopt.h>
#include <string.h>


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
	if(strlen(hex)==3){
		return CharToInt(hex[0]) * 16 * 16 + CharToInt(hex[1]) * 16 + CharToInt(hex[2]);
	}

	return 0;
}


void block_test(int fd)
{
	int i;
	unsigned char org_value[512];
	unsigned char value[512];

	printf("write:");
	for(i=0;i<512;i++)
	{
		if(i%16==0){
			printf("\n");
		}
		org_value[i]=(i%2==0)?0xaa:0x55;
		value[i]=(i%2==0)?0xaa:0x55;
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
		printf("%02x->%02x ",org_value[i], value[i]);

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
			"\t-h  --help  no paramter   Display this usage information.\n"
			"\t-l  --lseek	offset,	Setting Address Offset for read/write\n"
			"\t-b  --block	no paramter,	Write and read 512 bytes for testing\n"
			"\t-r  --read length, 	Read a byte from eeprom\n"
			"\t  			eg: -r 20\n"
			"\t-w  --write value,   Write data to eeprom\n"
			"\t  			eg: -w \"00 01 02 03 04\"\n" );
	exit(exit_code);
}
int main(int argc,char *argv[])
{
	int i,fd;
	unsigned char value[512]; /*驱动buffer的最大值为512*/
	int next_option;
	int f_lseek=0;//偏移
	int f_rw=-1;// 0读取，1写入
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
				f_lseek = StringToInt(optarg);
				break;
			case 'r':
				f_rw = 0;
				f_rw_len = StringToInt(optarg);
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
		printf("app:open at24c04 device failed\n");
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
		printf("read(%d):\n", f_rw_len);
		read(fd,value,f_rw_len);
		format_show(f_lseek,value,f_rw_len);
	}

	close(fd);
	return 0;
}
