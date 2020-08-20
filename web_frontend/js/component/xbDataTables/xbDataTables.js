/**
 * Created by yangchunlei on 2016/12/2.
 */
'use strict';

define(['jquery', 'datatables', 'dataTablesColResize'], function ($, datatables, dataTablesColResize) {
    return function (table) {
        //全选按钮
        $("th.select-checkbox").on("click", function () {
            if ($(this).children("label").hasClass("c-checkbox__label-click")) {
                $(this).children("label").removeClass("c-checkbox__label-click");
            } else {
                $(this).children("label").addClass("c-checkbox__label-click");
            }
            if (!$(this).parents("tr").hasClass("selected")) {
                $(this).parents("tr").addClass("selected");
                table.rows("tr").select();
                $(".selected td label.c-checkbox__label:first-child").addClass("c-checkbox__label-click");
            } else {
                $(".selected td label.c-checkbox__label:first-child").removeClass("c-checkbox__label-click");
                $(this).parents("tr").removeClass("selected");
                table.rows("tr").deselect();
            }
        });

        if ($("th:first-child").has("select-checkbox")) {
            $("th.select-checkbox").append($("<label class='c-checkbox__label'></label>"));
            $(".dataTables_scrollBody th.select-checkbox label").remove();
            $(".dataTables_scrollHeadInner table").css("border-bottom", "none");
        }

        //每行首列按钮
        var updateTable = function updateTable() {
            $("td.select-checkbox").unbind();
            $("td.select-checkbox").on("click", function (event) {
                event.preventDefault();
                event.stopPropagation();
                if ($(this).children("label").hasClass("c-checkbox__label-click")) {
                    $(this).children("label").removeClass("c-checkbox__label-click");
                    $(this).parents("tr").removeClass("selected");
                } else {
                    $(this).children("label").addClass("c-checkbox__label-click");
                    $(this).parents("tr").addClass("selected");
                }

                if ($("tbody tr.selected").length == $("tbody tr").length) {
                    $("th.select-checkbox").parents("tr").addClass("selected");
                    $("th.select-checkbox").children("label").addClass("c-checkbox__label-click");
                } else {
                    $("th.select-checkbox").parents("tr").removeClass("selected");
                    $("th.select-checkbox").children("label").removeClass("c-checkbox__label-click");
                }
                // if ($(this).children("label").hasClass("c-checkbox__label-click")) {
                //     $(this).children("label").removeClass("c-checkbox__label-click");
                // } else {
                //     $(this).children("label").addClass("c-checkbox__label-click");
                // }
                // if ($(this).parents("tr").hasClass("selected")) {
                //     $("th.select-checkbox").parents("tr").removeClass("selected");
                //     $("th.select-checkbox").children("label").removeClass("c-checkbox__label-click");
                // } else {
                //     if ($("tbody tr.selected").length + 1 == $("tbody tr").length) {
                //         $("th.select-checkbox").parents("tr").addClass("selected");
                //         $("th.select-checkbox").children("label").addClass("c-checkbox__label-click");
                //     }
                //     //$("th.select-checkbox").parents("tr").addClass("selected");
                // }
            });
            $("tr").unbind();
            $("tr").on("click", function (event) {
                event.preventDefault();
                event.stopPropagation();
                $(this).children("td.select-checkbox").trigger("click");
            });

            if ($("th:first-child").has("select-checkbox")) {
                $("th:first-child").removeClass("sorting_asc");
                $("th:first-child").removeClass("sorting");
                $("th:first-child").addClass("sorting_disabled");
            }

            if ($("th:first-child").has("select-checkbox")) {
                $("td.select-checkbox").each(function () {
                    if ($(this)[0].childNodes && $(this)[0].childNodes.length == 0 || !$(this)[0].childNodes) {
                        $(this).append($("<label class='c-checkbox__label'></label>"));
                    }
                });
                $("td:first-child").css("text-align", "center");
                $("th:first-child").removeClass("sorting_asc");
                $("th:first-child").removeClass("sorting");
                $("th:first-child").addClass("sorting_disabled");
            }

            $("td").each(function (index, domEle) {
                $(domEle).attr("title", domEle.innerText);
            });

            $("th").each(function (index, domEle) {
                $(domEle).attr("title", domEle.innerText);
            });
        };

        var updateStyle = function updateStyle() {
            var thLength = $(".dataTables_scrollHeadInner th[data-column-index]")[$(".dataTables_scrollHeadInner th[data-column-index]").length - 1].getAttribute("data-column-index");
            for (var i = 0; i <= thLength; i++) {
                if ($(".dataTables_scrollBody th[data-column-index=" + i + "]")[0]) {
                    $(".dataTables_scrollHeadInner th[data-column-index=" + i + "]").innerWidth(0);
                    $(".dataTables_scrollHeadInner th[data-column-index=" + i + "]").innerWidth($(".dataTables_scrollBody th[data-column-index=" + i + "]")[0].clientWidth);
                    $(".dataTables_scrollHeadInner th[data-column-index=" + i + "]").outerWidth(0);
                    $(".dataTables_scrollHeadInner th[data-column-index=" + i + "]").outerWidth($(".dataTables_scrollBody th[data-column-index=" + i + "]")[0].offsetWidth);
                    $(".dataTables_scrollHeadInner th[data-column-index=" + i + "]")[0].style.width = "0px";
                    $(".dataTables_scrollHeadInner th[data-column-index=" + i + "]")[0].style.width = $(".dataTables_scrollBody th[data-column-index=" + i + "]")[0].style.width;
                }
            }
        };

        updateTable();

        return {
            getSelected: function getSelected() {
                var selectList = [];
                for (var i = 0; i < $("tbody tr.selected").length; i++) {
                    var children = [];
                    for (var j = 1; j < $("tbody tr.selected")[i].children.length; j++) {
                        children.push($("tbody tr.selected")[i].children[j].innerText);
                    }
                    selectList.push(children);
                }
                return selectList;
            },
            updateRow: function updateRow(index, arr) {
                var selecter = "tbody tr:eq(" + index + ")";
                for (var i = 1; i < $(selecter)[0].children.length; i++) {
                    if (arr[i - 1]) {
                        $(selecter)[0].children[i].innerText = arr[i - 1];
                    }
                }
            },
            updateTable: updateTable,
            updateStyle: updateStyle
        };
    };
});

//# sourceMappingURL=xbDataTables.js.map