#pragma once
#include "common/types.h"
#include <iostream>
#include <optional>
#include <string>
#include"storage/record_file.h"
struct LogRecord {
  FixedString<30> operator_id;
  int operator_privilege = 0;
  FixedString<16> action;
  FixedString<120> detail;
};
struct FinanceRecord {
  bool is_income = true;
  Cents128 amount_cents = 0;
  Cents128 prefix_income = 0;
  Cents128 prefix_expense = 0;
  FixedString<20> isbn;
  FixedString<30> operator_id;
  int quantity = 0;
};
class LogManager {
public:
  LogManager();
  void recordFinance(bool is_income, Cents128 amount_cents,
                     const std::string &isbn, int quantity,
                     const std::string &op_id);
  void recordLog(const std::string &op_id, int privilege,
                 const std::string &action, const std::string &detail);
  bool showFinance(const std::optional<int> &count, std::ostream &out);
  void reportFinance(std::ostream &out);
  void showLog(std::ostream &out);
  void reportEmployee(std::ostream &out);

private:
  RecordFile<FinanceRecord> finance;
  RecordFile<LogRecord> logs;
};
 