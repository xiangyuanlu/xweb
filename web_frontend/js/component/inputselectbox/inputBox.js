/**
 * Created by xiaozui on 2016/7/8.
 */
'use strict';

define(['css!js/component/inputselectbox/inputselectbox.css'], function () {
    function getPropertyValue(el, prop) {
        if (!el) return undefined;
        if (el.nodeType !== Node.ELEMENT_NODE) return undefined;

        var propValue = window.getComputedStyle(el, null).getPropertyValue(prop);
        return parseFloat(propValue);
    }

    function initComponent(options, callback) {
        var optionsHtml = options.reduce(function (p, c) {
            return p + '<div class="optionClass" id="' + c.optionsId + '" data-id="' + c.optionsId + '">' + c.optionsName + '</div>';
        }, '');

        return '\n            <div class="outDivClass" tabindex="0">\n                <div class="inputSelectClass">\n                    <input class="inputClass" type="text" optionidlabel="" autocomplete="off" value="">\n                    <div class="trangleClass"></div>\n                </div>\n                <div class="selectClass">\n                    ' + optionsHtml + '\n                </div>\n            </div>\n        ';
    }

    function initEvent(oContainer, callback) {
        var oInput = oContainer.querySelector('.inputClass'),
            oTriangle = oContainer.querySelector('.trangleClass'),
            oSelect = oContainer.querySelector('.selectClass');

        document.onclick = function (e) {
            if (!e.target.matches('.focusInput') && !e.target.matches('.trangleClass')) {
                setTimeout(function () {
                    var currentInput = document.getElementsByClassName("focusInput");
                    if (currentInput && currentInput.length > 0) {
                        toggleSelectHeight(currentInput[0].parentNode.parentNode.parentNode, currentInput[0].parentNode.nextSibling.nextSibling, 'hide');
                        currentInput[0].classList.add("blurInput");
                        currentInput[0].classList.remove("focusInput");
                    }
                    var blurInput = document.getElementsByClassName("blurInput");
                    if (blurInput && blurInput.length > 0) {
                        for (var i = 0; i < blurInput.length; i++) {
                            toggleSelectHeight(blurInput[i].parentNode.parentNode.parentNode, blurInput[i].parentNode.nextSibling.nextSibling, 'hide');
                        }
                    }
                }, 300);
            }
        };

        oInput.addEventListener('focus', function () {
            // 如果当前选中的值是options里面的一个 将当前值变为placeholder 并清空当前值
            var oOptions = oContainer.querySelectorAll('.optionClass');
            var key = this.value.toLocaleLowerCase(); // 当前值
            var contentText = '';
            var flag = false;
            for (var i = 0; i < oOptions.length; i++) {
                var oOption = oOptions[i];
                contentText = oOption.textContent; // option
                if (oOption.textContent.toLocaleLowerCase() === key) {
                    flag = true;
                }
            }
            if (flag) {
                for (var i = 0; i < oOptions.length; i++) {
                    oOptions[i].classList.remove('option-hide');
                }
            }
            toggleSelectHeight(oContainer, oSelect, 'show');
            if (document.querySelector(".focusInput")) {
                document.querySelector(".focusInput").classList.add("blurInput");
                document.querySelector(".focusInput").classList.remove("focusInput");
            }
            oInput.classList.remove("blurInput");
            oInput.classList.add("focusInput");
            var blurInput = document.getElementsByClassName("blurInput");
            if (blurInput && blurInput.length > 0) {
                for (var i = 0; i < blurInput.length; i++) {
                    toggleSelectHeight(blurInput[i].parentNode.parentNode.parentNode, blurInput[i].parentNode.nextSibling.nextSibling, 'hide');
                }
            }
        }, false);
        oInput.addEventListener('keyup', function (e) {
            var oOptions = oContainer.querySelectorAll('.optionClass');
            var key = this.value.toLocaleLowerCase();
            var contentText = '';
            for (var i = 0; i < oOptions.length; i++) {
                var oOption = oOptions[i];
                contentText += oOption.textContent;
                if (oOption.textContent.toLocaleLowerCase().includes(key)) {
                    oOption.classList.remove('option-hide');
                } else {
                    oOption.classList.remove('option-hide');
                    oOption.classList.add('option-hide');
                }
            }

            oSelect.style.height = getOptionsHeight(oContainer);

            oInput.setAttribute('optionidlabel', this.value);
            oInput.setAttribute('value', this.value);

            // $(oTriangle).trigger('click');
            toggleSelectHeight(oContainer, oSelect, contentText.toLocaleLowerCase().includes(key) ? 'show' : 'hide');
        });
        oTriangle.addEventListener('click', function (ev) {
            moveFocusToInput(oInput, ev);
        }, false);
        oSelect.addEventListener('click', function (ev) {
            var isOption = ev.target.classList.contains('optionClass');
            if (isOption) {
                oInput.setAttribute('optionidlabel', ev.target.dataset.id);
                oInput.setAttribute('value', ev.target.innerHTML);
                oInput.optionidlabel = ev.target.dataset.id;
                oInput.value = ev.target.innerHTML;
                oInput.title = ev.target.innerHTML;
                callback && callback(ev.target);
            }
            moveFocusToInput(oInput, ev);
        });
    }

    function toggleSelectHeight(oContainer, oSelect, show) {
        var bottomBorderHeight = getPropertyValue(oSelect, 'border-bottom-width'),
            fullHeight = getOptionsHeight(oContainer) + bottomBorderHeight + 'px';

        switch (show) {
            case "hide":
                oSelect.style.height = 0;
                oSelect.style.zIndex = 999;
                break;
            case "show":
                oSelect.style.height = fullHeight;
                oSelect.style.zIndex = 1000;
                break;
            case "toggle":
                var curHeight = getPropertyValue(oSelect, 'height'),
                    isHide = curHeight === bottomBorderHeight;

                oSelect.style.height = isHide ? fullHeight : 0;
                oSelect.style.zIndex = isHide ? 1000 : 999;
        }
        if (parseInt(oSelect.style.height) != "0") {
            oSelect.className = "selectClass selectClassBorder";
        } else {
            oSelect.className = "selectClass";
            // oSelect.style.border = "none";
        }
    }

    function getOptionsHeight(oContainer) {
        var oOptions = oContainer.querySelectorAll('.optionClass:not(.option-hide)'),
            optionHeight = getPropertyValue(oOptions[0], 'height');

        return optionHeight !== undefined ? optionHeight * oOptions.length : 0;
    }

    function moveFocusToInput(oInput, ev) {
        oInput.focus();
        //if you call HTMLElement.focus() from a mousedown event,
        //you must call below code to keep the focus from leaving the HTMLElement
        ev.preventDefault();
    }

    function getValue(oContainer) {
        var oInput = oContainer.querySelector('.inputClass');
        return {
            optionsId: oInput.getAttribute('optionIdlabel'),
            optName: oInput.getAttribute('value')
        };
    }

    function init(oContainer, data) {
        oContainer.innerHTML = initComponent(data.optionObjs);
        initEvent(oContainer, data.callBackFunc);
    }

    return function (data) {
        var oContainer = document.querySelector(data.parentsDiv);

        init(oContainer, data);

        this.getValue = getValue.bind(this, oContainer);
    };
});