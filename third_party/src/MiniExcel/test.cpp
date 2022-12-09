#include "MiniExcelReader.h"
#include <iostream>
#include <string.h>

using namespace std;

int main(int argc, const char *argv[])
{
    MiniExcelReader::ExcelFile x;
    if (!x.open("./lecs.xlsx")){
        printf("can't open.");
        return 1;
    }	
	for(auto  &s : x.sheets()){
		std::cout<<s.getName()<<std::endl;		
		if(s.getName()!= "����_��"){
			continue;
		}
		auto const row = s.getDimension();
		std::cout<<"row:"<<row.firstRow<<" "<<row.lastRow<<std::endl;
		std::cout<<"cell:"<<row.firstCol<<" "<<row.lastCol<<std::endl;
		for (int r = row.firstRow; r < row.lastRow; r++){
			for (int c = row.firstCol; c < row.lastCol; c++){
				auto cell = s.geCell(r, c);
				if(cell){
					if(cell->value!=""){
						std::cout<<cell->value<<std::endl;
					}					
				}				
			}       
		}
	}
    return 0;
}