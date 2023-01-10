#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <memory>
#include <iostream>
#include "xlnt/xlnt.hpp"
//#include "xl/libxl.h"
using namespace std;
//using namespace libxl;
/*
int main(int argc, char **argv) {
    Book* book = xlCreateBook();
    if(book)
    {
        if(book->load("example.xls"))
        {
            Sheet* sheet = book->getSheet(0);
            if(sheet)
            {
                const char* s = sheet->readStr(2, 1);
                if(s) std::cout << s << std::endl;

                double d = sheet->readNum(3, 1);
                std::cout << d << std::endl;

                int year, month, day;
                book->dateUnpack(sheet->readNum(4, 1), &year, &month, &day);
                std::cout << year << "-" << month << "-" << day << std::endl;
            }
        }

        book->release();
    }

    return 0;
}*/


int main(int argc, char **argv) {
    xlnt::workbook wb;
    cout<<"1"<<endl;
    wb.load("./th.xlsx");
    cout<<"2"<<endl;
    for (auto& s : wb.sheet_titles()) {
        cout<<"title:"<<s<<endl;
    }
    xlnt::worksheet s = wb.sheet_by_title("Sheet1");
    int r_start = (int)s.lowest_row(), r_end = (int)s.highest_row();
    int c_start = (int)s.lowest_column().index, c_end = (int)s.highest_column().index;
    cout<<"r s:"<<r_start<<", e:"<<r_end<<endl;
    cout<<"c s:"<<c_start<<", e:"<<c_end<<endl;
    return 1;
}
