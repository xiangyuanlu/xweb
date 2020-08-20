;
(function (f) {
    // CommonJS
    if (typeof exports === "object" && typeof module !== "undefined") {
        module.exports = f(require('react'), require('react-dom'), require('css!js/component/panigition/panigition.css'));

        // RequireJS
    } else if (typeof define === "function" && define.amd) {
        define(['react', 'react-dom', 'css!js/component/panigition/panigition.css'], f);
    } else {
        var g;
        if (typeof window !== "undefined") {
            g = window;
        } else if (typeof global !== "undefined") {
            g = global;
        } else if (typeof self !== "undefined") {
            g = self;
        } else {
            g = this;
        }
        g.Panigition = f(g.React, g.React.__SECRET_DOM_DO_NOT_USE_OR_YOU_WILL_BE_FIRED);
    }
})(function (React, ReactDOM) {
    var Panigition = React.createClass({
        displayName: 'Panigition',

        propTypes: {
            current: React.PropTypes.number,
            pageSum: React.PropTypes.number.isRequired,
            pageList: React.PropTypes.array, // Added by huangfang on 2017.11.27
            fn: React.PropTypes.func
        },
        statics: {
            close: function close(parentNode) {
                ReactDOM.unmountComponentAtNode(parentNode);
            }
        },
        getDefaultProps: function getDefaultProps() {
            return {
                current: 1,
                fn: function fn() {
                }
            };
        },
        getInitialState: function getInitialState() {
            return this.props;
        },
        renderLis: function renderLis() {
            var _this = this;

            var indexArr = [];
            var mLen = 10;
            var _state = this.state;
            var current = _state.current;
            var pageSum = _state.pageSum;
            var pageList = _state.pageList;

            if (pageSum <= mLen) {
                while (pageSum--) {
                    indexArr.unshift(pageSum + 1);
                }
            } else {
                indexArr = [1, 2, 3, 4, 5, 6, 7, 8, "...", pageSum];
                //和前半部分超过可显示区域，和结尾部分相差超过4个
                if (current > 6 && pageSum - current > 4) {
                    indexArr[1] = "...";
                    [2, 3, 4].forEach(function (val, i) {
                        indexArr[val] = current - 3 + i;
                    });
                    indexArr[5] = current;
                    [6, 7].forEach(function (val, i) {
                        indexArr[val] = current + 1 + i;
                    });
                    indexArr[8] = "...";
                    indexArr[9] = pageSum;
                } else if (current >= pageSum - 4) {
                    indexArr[0] = 1;
                    indexArr[1] = "...";
                    [2, 3, 4, 5, 6, 7, 8, 9].forEach(function (val, i) {
                        indexArr[val] = pageSum - 7 + i;
                    });
                }
            }
            setTimeout(function () {
                //[].slice.call(document.getElementsByClassName("pageNum")).forEach(function(ele){
                [].slice.call(pageList ? pageList : document.getElementsByClassName("pageNum")).forEach(function (ele) {
                    if (ele.innerText == current) {
                        ele.className = "pageNum current";
                    } else {
                        ele.className = "pageNum";
                    }
                });
            }, 100);
            return indexArr.map(function (val, i) {
                var html = '',
                    noClick = false;
                if ((i === 1 || i === 8) && val === '...') {
                    html = '...';
                    noClick = true;
                } else {
                    html = '<a href="javascript:void(0)" data-val=' + val + '>' + val + '</a>';
                }
                return React.createElement('li', {
                    key: i,
                    className: 'pageNum',
                    onClick: _this.handleClick.bind(_this, val, noClick),
                    dangerouslySetInnerHTML: {__html: html}
                });
            });
        },
        handleClick: function handleClick(current, noClick, event) {
            // -- start add by hf on 2017.11.27
            var pageList;
            if (!noClick) {
                //event.persist();   //event持久化，使得获取到的是真正的DOM节点，否则event指的是当前react
                pageList = event.currentTarget.parentNode.querySelectorAll('.pageNum');
            } else {
                pageList = noClick.currentTarget.parentNode.querySelectorAll('.pageNum');
            }
            this.setState({pageList: pageList});
            // -- end add by hf on 2017.11.27
            if (current == 1 && this.state.current == 1 || current == this.state.pageSum && this.state.current == this.state.pageSum) return;
            if (current < 1 || current > this.state.pageSum) return;
            if (noClick === true) return;
            this.setState({current: current});
            this.props.fn(current);
            setTimeout(function () {
                //[].slice.call(document.getElementsByClassName("pageNum")).forEach(function(ele){
                [].slice.call(pageList).forEach(function (ele) {
                    // -- Changed by hf on 2017.11.27
                    if (ele.innerText == current) {
                        ele.className = "pageNum current";
                    } else {
                        ele.className = "pageNum";
                    }
                });
            }, 100);
        },
        updateComponent: function updateComponent(pageSum, current) {
            this.setState({
                current: typeof current != "undefined" ? current : this.state.current,
                pageSum: typeof pageSum != "undefined" ? pageSum : this.state.pageSum
            });
        },
        render: function render() {
            var _state2 = this.state;
            var current = _state2.current;
            var pageSum = _state2.pageSum;
            var prev = current - 1;
            var next = current + 1;
            var first = current === 1 ? '-none' : '';
            var last = current === pageSum ? '-none' : '';
            if (pageSum) {
                return React.createElement(
                    'ul',
                    {className: 'panigition'},
                    React.createElement(
                        'li',
                        {onClick: this.handleClick.bind(this, 1)},
                        React.createElement('i', {className: 'pageButton-first' + first})
                    ),
                    React.createElement(
                        'li',
                        {onClick: this.handleClick.bind(this, prev)},
                        React.createElement('i', {className: 'pageButton-prev' + first})
                    ),
                    this.renderLis(),
                    React.createElement(
                        'li',
                        {onClick: this.handleClick.bind(this, next)},
                        React.createElement('i', {className: 'pageButton-next' + last})
                    ),
                    React.createElement(
                        'li',
                        {onClick: this.handleClick.bind(this, pageSum)},
                        React.createElement('i', {className: 'pageButton-last' + last})
                    )
                );
            } else {
                return null;
            }
        },
        componentWillReceiveProps: function componentWillReceiveProps(nextProps) {
            if (this.props.current !== nextProps.current || this.props.pageSum !== nextProps.pageSum) {
                this.setState(nextProps);
            }
        }
    });

    return function (el) {
        var sum = arguments.length <= 1 || arguments[1] === undefined ? 0 : arguments[1];
        var fn = arguments.length <= 2 || arguments[2] === undefined ? function () {
        } : arguments[2];

        var instance = ReactDOM.render(React.createElement(Panigition, {pageSum: sum, fn: fn}), el);
        return {
            update: function update(_ref) {
                var pageSum = _ref.pageSum;
                var current = _ref.current;

                instance.updateComponent(pageSum, current);
            },
            getIndex: function getIndex() {
                return instance.state.current;
            }
        };
    };
});