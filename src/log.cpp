#include "core/log.h"

#include <iomanip>

LogManager::LogManager() : finance("finance.dat"), logs("log.dat") {}

void LogManager::recordFinance(bool is_income, Cents128 amount_cents, const std::string& isbn, int quantity, const std::string& op_id) {
  int n = finance.size();
  Cents128 prev_income = 0;
  Cents128 prev_expense = 0;
  if (n > 0) {
    FinanceRecord last = {};
    finance.read(n - 1, last);
    prev_income = last.prefix_income;
    prev_expense = last.prefix_expense;
  }
  FinanceRecord cur = {};
  cur.is_income = is_income;
  cur.amount_cents = amount_cents;
  cur.prefix_income = prev_income + (is_income ? amount_cents : 0);
  cur.prefix_expense = prev_expense + (is_income ? 0 : amount_cents);
  cur.isbn = isbn;
  cur.operator_id = op_id.empty() ? std::string("guest") : op_id;
  cur.quantity = quantity;
  finance.append(cur);
}
void LogManager::recordLog(const std::string& op_id, int privilege, const std::string& action, const std::string& detail) {
  LogRecord cur = {};
  cur.operator_id = op_id.empty() ? std::string("guest") : op_id;
  cur.operator_privilege = privilege;
  cur.action = action;
  cur.detail = detail;
  logs.append(cur);
}
bool LogManager::showFinance(const std::optional<int>& count, std::ostream& out) {
  int n = finance.size();
  if (!count.has_value()) {
    if (n == 0) {
      out << "+ 0.00 - 0.00\n";
      return true;
    }
    FinanceRecord last = {};
    finance.read(n - 1, last);
    out << "+ " << formatCents(last.prefix_income) << " - " << formatCents(last.prefix_expense) << '\n';
    return true;
  }
  int cnt = *count;
  if (cnt < 0 || cnt > n) return false;
  if (cnt == 0) {
    out << '\n';
    return true;
  }
  FinanceRecord last = {};
  finance.read(n - 1, last);
  Cents128 inc = last.prefix_income;
  Cents128 exp = last.prefix_expense;
  if (cnt < n) {
    FinanceRecord prev = {};
    finance.read(n - 1 - cnt, prev);
    inc -= prev.prefix_income;
    exp -= prev.prefix_expense;
  }
  out << "+ " << formatCents(inc) << " - " << formatCents(exp) << '\n';
  return true;
}

void LogManager::reportFinance(std::ostream& out) {
  int n = finance.size();
  out << "==================== Finance Report ====================\n";
  if (n == 0) {
    out << "(No transactions)\n";
    out << "Total Income : 0.00\n";
    out << "Total Expense: 0.00\n";
    out << "Net Profit   : 0.00\n";
    return;
  }

  out << std::left << std::setw(6) << "ID" << std::setw(8) << "Type" << std::setw(22) << "ISBN" << std::setw(10) << "Qty" << std::setw(16) << "Amount" << "Operator\n";
  out << "--------------------------------------------------------\n";

  FinanceRecord cur = {};
  for (int i = 0; i < n; ++i) {
    finance.read(i, cur);
    std::string sign_amt = (cur.is_income ? "+" : "-") + formatCents(cur.amount_cents);
    out << std::left << std::setw(6) << (i + 1) << std::setw(8) << (cur.is_income ? "SALE" : "IMPORT") << std::setw(22) << cur.isbn.str() << std::setw(10) << cur.quantity << std::setw(16) << sign_amt
        << cur.operator_id.str() << '\n';
  }

  out << "--------------------------------------------------------\n";
  out << "Total Income : " << formatCents(cur.prefix_income) << '\n';
  out << "Total Expense: " << formatCents(cur.prefix_expense) << '\n';
  out << "Net Profit   : " << formatCents(cur.prefix_income - cur.prefix_expense) << '\n';
}

void LogManager::reportEmployee(std::ostream& out) {
  int n = logs.size();
  out << "=================== Employee Report ====================\n";
  out << std::left << std::setw(6) << "ID" << std::setw(20) << "Employee" << std::setw(6) << "Priv" << std::setw(12) << "Action" << "Detail\n";
  out << "--------------------------------------------------------\n";

  int shown = 0;
  for (int i = 0; i < n; ++i) {
    LogRecord cur = {};
    logs.read(i, cur);
    if (cur.operator_privilege < 3) continue;
    ++shown;
    out << std::left << std::setw(6) << shown << std::setw(20) << cur.operator_id.str() << std::setw(6) << cur.operator_privilege << std::setw(12) << cur.action.str() << cur.detail.str() << '\n';
  }
  if (shown == 0) out << "(No employee records)\n";
}

void LogManager::showLog(std::ostream& out) {
  int log_n = logs.size();
  out << "====================== System Log ======================\n";
  out << "[Operations]\n";
  if (log_n == 0) {
    out << "(No operation logs)\n";
  } else {
    for (int i = 0; i < log_n; ++i) {
      LogRecord cur = {};
      logs.read(i, cur);
      out << '#' << (i + 1) << " [" << cur.operator_id.str() << " {" << cur.operator_privilege << "}] " << cur.action.str() << " | " << cur.detail.str() << '\n';
    }
  }

  int fin_n = finance.size();
  out << "[Transactions]\n";
  if (fin_n == 0) {
    out << "(No transactions)\n";
  } else {
    for (int i = 0; i < fin_n; ++i) {
      FinanceRecord cur = {};
      finance.read(i, cur);
      out << '#' << (i + 1) << ' ' << (cur.is_income ? "SALE  " : "IMPORT") << " | isbn=" << cur.isbn.str() << " qty=" << cur.quantity << " amount=" << (cur.is_income ? "+" : "-")
          << formatCents(cur.amount_cents) << " by " << cur.operator_id.str() << '\n';
    }
  }
}
