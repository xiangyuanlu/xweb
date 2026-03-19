define(["i18n!page/spot_curve/nls/vars"], function (vars) {
  var MINUTE = 60;
  var HOUR = 60 * MINUTE;
  var A_DAY_TIME = 24 * HOUR;

  var customTime = function (start, end) {
    var startTimeObj = getTimeRange(new Date(start));
    var endTimeObj = getTimeRange(new Date(end));
    var timeDiff = endTimeObj.time - startTimeObj.time;

    var dayOfMonth = new Date(
      startTimeObj.year,
      startTimeObj.month + 1,
      0
    ).getDate();

    if (timeDiff <= 5 * MINUTE) {
      return config.interval.last_hour.slice(0, 2);
    } else if (timeDiff <= HOUR) {
      return config.interval.last_hour;
    } else if (timeDiff <= 2 * A_DAY_TIME) {
      return config.interval.today;
    } else if (timeDiff <= dayOfMonth * A_DAY_TIME) {
      return config.interval.week;
    } else if (timeDiff < 2 * dayOfMonth * A_DAY_TIME) {
      return config.interval.year.filter((i) => i.value !== "hour");
    }

    // 如果是一个月开始
    var { year, month, date, hour, minute, second } = startTimeObj;
    var startDateNumber = second + minute + hour + date;
    var yearDiff = endTimeObj.year - year;
    var monthDiff = endTimeObj.month - month;
    // 总月数
    var monthCount =
      monthDiff + (startDateNumber === 1 ? 1 : 0) + 12 * yearDiff;

    if (monthCount > 1 && monthCount <= 12) {
      return config.interval.year;
    } else {
      return config.interval.year.filter((i) => i.value !== "hour");
    }
  };

  var getTimeRange = function (timeDate) {
    var year = timeDate.getFullYear();
    var month = timeDate.getMonth();
    var date = timeDate.getDate();
    var hour = timeDate.getHours();
    var minute = timeDate.getMinutes();
    var second = timeDate.getSeconds();
    var time = timeDate.getTime() / 1000;
    return { time, year, month, date, hour, minute, second };
  };

  const config = {
    interval: {
      last_hour: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.five, value: "five" },
        { label: vars.ten, value: "ten" },
      ],
      today: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.five, value: "five" },
        { label: vars.ten, value: "ten" },
        { label: vars.hour, value: "hour" },
      ],
      week: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
      ],
      month: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
      ],
      year: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
        { label: vars.month, value: "month" },
      ],
      last_day: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.five, value: "five" },
        { label: vars.ten, value: "ten" },
        { label: vars.hour, value: "hour" },
      ],
      last_week: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
      ],
      last_month: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
      ],
      last_three_month: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
        { label: vars.month, value: "month" },
      ],
      last_year: [
        { label: vars.originalData, value: "originalData" },
        { label: vars.hour, value: "hour" },
        { label: vars.day, value: "day" },
        { label: vars.month, value: "month" },
      ],
      custom: function (start, end) {
        return customTime(start, end);
      },
    },
    aggregator: {
      hour: "first",
      day: "first",
      month: "first",
    },
  };
  return config;
});
