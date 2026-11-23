class Account {
    int balance;
    int failures = 0;

    Account(int opening) {
        balance = opening;
    }

    void deposit(int amount) {
        balance += amount;
    }

    boolean withdraw(int amount) {
        if (amount > balance) {
            failures++;
            return false;
        }
        balance -= amount;
        return true;
    }
}

public class BankAccount {

    public static int simulate(int rounds, int amount) {
        Account account = new Account(10);
        for (int i = 1; i <= rounds; i++) {
            account.deposit(i);
            account.withdraw(amount);
        }
        return account.balance * 100 + account.failures;
    }
}
