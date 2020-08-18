"use strict";

function SplitPage(elementId, totalCount, callBack, pageSize, sizeGroup) {
    var _this2 = this;

    this.pageSize = pageSize || 20; //每页记录数
    this.totalCount = totalCount; //总记录数
    this.sizeGroup = sizeGroup || [10, 20, 50]; //可选择每页记录数
    this.startPage = 1; //首页
    this.endPage = 0; //尾页
    this.currentPage = 1; //当前页
    this.elementObj = document.getElementById(elementId); //分页系统容器
    this.pages = 0; //总页数，计算得到
    this.callBack = callBack; //回调
    var _this = this;
    var startImg = "../../js/component/panigition/image/first.png";
    var lastImg = "../../js/component/panigition/image/prev.png";
    var nextImg = "../../js/component/panigition/image/next.png";
    var endImg = "../../js/component/panigition/image/last.png";
    this.init = function () {
        _this2.pages = Math.ceil(_this2.totalCount / _this2.pageSize);
        _this2.endPage = _this2.pages;
        _this2.createPage();
        _this2.addEvent();
    };
    this.createPage = function () {
        var html = "<span>每页显示</span>\n                   <select class=\"choosePageSize\">";
        _this2.sizeGroup.forEach(function (item, index) {
            html += _this2.pageSize == item ? "\n                          <option selected=\"selected\" value=" + item + ">" + item + "</option>" : "<option value=" + item + ">" + item + "</option>";
        });

        html += "</select>\n                 <span>条消息,共</span><span id=\"sp-total-page\">" + _this2.endPage + "</span><span>页</span>\n                 <div style=\"float: right;margin-right: 10px;cursor: pointer;\">\n                 <img class=\"sp-to-startpage\" src=" + startImg + " style=\"cursor: pointer;\">\n                 <img class=\"sp-to-lastpage\" src=" + lastImg + " style=\"cursor: pointer;\">\n                 <span id=\"sp-last-page\"  readonly=\"readonly\" style=\"cursor: pointer;width: 20px;border: 0;text-align: center;\"></span>\n                 <input id=\"sp-current-page\" value=" + _this2.currentPage + " readonly=\"readonly\" style=\"background-color: #CFECFF;width: 20px;border: 0;text-align: center;cursor: pointer;\">\n                 <span id=\"sp-next-page\"  readonly=\"readonly\" style=\"cursor: pointer;width: 20px;border: 0;text-align: center;\"></span>\n                 <img class=\"sp-to-nextpage\" src=" + nextImg + " style=\"cursor: pointer;\">\n                 <img class=\"sp-to-endpage\" src=" + endImg + " style=\"cursor: pointer;\">\n                 </div>";
        $(_this2.elementObj).append(html);
        _this2.showLastPage();
        _this2.showNextPage();
    };

    this.addEvent = function () {
        $("#sp-last-page").click(function () {
            _this2.toLastPage();
        });

        $("#sp-next-page").click(function () {
            _this2.toNextPage();
        });

        $(".sp-to-startpage").click(function () {
            _this2.toStartPage();
        });

        $(".sp-to-endpage").click(function () {
            _this2.toEndPage();
        });

        $(".sp-to-lastpage").click(function () {
            _this2.toLastPage();
        });

        $(".sp-to-nextpage").click(function () {
            _this2.toNextPage();
        });

        $(".choosePageSize").change(function () {
            _this2.choosePageSize();
        });
    };

    this.toStartPage = function () {
        if (_this2.currentPage != _this2.startPage) {
            _this2.currentPage = _this2.startPage;
            $("#sp-current-page").val(_this2.currentPage);
            _this.callBack(_this2.currentPage, _this2.pageSize);
            _this2.showLastPage();
            _this2.showNextPage();
        }
    };

    this.toEndPage = function () {
        if (_this2.currentPage != _this2.endPage) {
            _this2.currentPage = _this2.endPage;
            $("#sp-current-page").val(_this2.currentPage);
            _this.callBack(_this2.currentPage, _this2.pageSize);
            _this2.showLastPage();
            _this2.showNextPage();
        }
    };

    this.toLastPage = function () {
        if (_this2.currentPage != _this2.startPage) {
            _this2.currentPage = _this2.currentPage - 1;
            $("#sp-current-page").val(_this2.currentPage);
            _this.callBack(_this2.currentPage, _this2.pageSize);
            _this2.showLastPage();
            _this2.showNextPage();
        }
    };

    this.toNextPage = function () {
        if (_this2.currentPage != _this2.endPage) {
            _this2.currentPage = _this2.currentPage + 1;
            $("#sp-current-page").val(_this2.currentPage);
            _this.callBack(_this2.currentPage, _this2.pageSize);
            _this2.showLastPage();
            _this2.showNextPage();
        }
    };

    this.choosePageSize = function () {
        _this2.pageSize = $(".choosePageSize").val();
        _this2.pages = Math.ceil(_this2.totalCount / _this2.pageSize);
        _this2.endPage = _this2.pages;
        _this2.currentPage = _this2.startPage;
        $("#sp-current-page").val(_this2.currentPage);
        $("#sp-total-page").text(_this2.endPage);
        _this.callBack(_this2.currentPage, _this2.pageSize);
        _this2.showLastPage();
        _this2.showNextPage();
    };

    this.showNextPage = function () {
        if (_this2.currentPage < _this2.endPage) {
            $("#sp-next-page").text(_this2.currentPage + 1);
            $("#sp-next-page").css("display", "inline-block");
        } else {
            $("#sp-next-page").css("display", "none");
        }
    };

    this.showLastPage = function () {
        if (_this2.currentPage > _this2.startPage) {
            $("#sp-last-page").text(_this2.currentPage - 1);
            $("#sp-last-page").css("display", "inline-block");
        } else {
            $("#sp-last-page").css("display", "none");
        }
    };

    this.getPageState = function () {
        _this2.pageSize = $(".choosePageSize").val();
        _this2.currentPage = _this2.startPage;
        return {
            currentPage: _this2.currentPage,
            pageSize: _this2.pageSize
        };
    };
}

//# sourceMappingURL=split_page.js.map