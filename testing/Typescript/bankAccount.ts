class Account {
  balance: number;
  failures = 0;

  constructor(opening: number) {
    this.balance = opening;
  }

  deposit(amount: number): void {
    this.balance += amount;
  }

  withdraw(amount: number): boolean {
    if (amount > this.balance) {
      this.failures++;
      return false;
    }
    this.balance -= amount;
    return true;
  }
}

export function simulate(rounds: number, amount: number): number {
  const account = new Account(10);
  for (let i = 1; i <= rounds; i++) {
    account.deposit(i);
    account.withdraw(amount);
  }
  return account.balance * 100 + account.failures;
}
