define({
    root: {
        reopen: "关闭统计信息后，系统仍然会在后台进行统计，需要打开时再重新开启即可",
        displayComm:"展示通信质量统计",
        resetCommTips:"重置通信质量统计，通信质量统计中的所有数据重新开始计数",
        resetComm:"重置通信质量统计",
        limitComm:"用于限制通信参数输入的最小值，不能小于10ms，默认50ms",
        setLimitComm:'采集间隔最小值限制',
        getConfigFailed:"获取配置失败！",
        resetFailed:"重置失败",
        configPage:"配置页面",
        requestError: "请求出错",
    },
    "en-us": {
        reopen: 'After disabling statistics, the system continues collecting data in the background. Re-enable when needed',
        displayComm:"Display Communication Quality Statistics",
        resetCommTips:"Reset Communication Quality Statistics (All data will restart counting)",
        resetComm:"Reset Communication Quality Statistics",
        limitComm:"Communication parameter constraint: Value must be ≥ 10ms (default: 50ms)",
        setLimitComm:'Minimum Sampling Interval:',
        getConfigFailed:"Failed to Retrieve Configuration!",
        resetFailed:"Reset Failed",
        configPage:"Configuration Page",
        requestError: "Request Error",
    }
})