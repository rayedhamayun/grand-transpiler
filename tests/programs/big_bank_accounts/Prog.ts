abstract class Account {
    id: string;
    protected balance: number;
    history = "";

    constructor(id: string, opening: number) {
        this.id = id;
        this.balance = opening;
    }

    deposit(amount: number): void {
        this.balance += amount;
        this.note("+" + amount);
    }

    protected note(entry: string): void {
        this.history = this.history + (this.history === "" ? "" : ",") + entry;
    }

    getBalance(): number {
        return this.balance;
    }

    abstract withdraw(amount: number): boolean;

    abstract monthEnd(): void;

    abstract kind(): string;

    summary(): string {
        return this.kind() + " " + this.id + ": " + this.balance + " [" + this.history + "]";
    }
}

class Checking extends Account {
    private overdraft: number;
    private fee: number;

    constructor(id: string, opening: number, overdraft: number, fee: number) {
        super(id, opening);
        this.overdraft = overdraft;
        this.fee = fee;
    }

    withdraw(amount: number): boolean {
        if (this.balance - amount < -this.overdraft) {
            this.note("x" + amount);
            return false;
        }
        this.balance -= amount;
        this.note("-" + amount);
        return true;
    }

    monthEnd(): void {
        if (this.balance < 0) {
            this.balance -= this.fee;
            this.note("fee" + this.fee);
        }
    }

    kind(): string {
        return "checking";
    }
}

class Savings extends Account {
    private rate: number;
    private withdrawals = 0;
    private limit: number;

    constructor(id: string, opening: number, rate: number, limit: number) {
        super(id, opening);
        this.rate = rate;
        this.limit = limit;
    }

    withdraw(amount: number): boolean {
        if (this.withdrawals >= this.limit || amount > this.balance) {
            this.note("x" + amount);
            return false;
        }
        this.withdrawals++;
        this.balance -= amount;
        this.note("-" + amount);
        return true;
    }

    monthEnd(): void {
        const interest = Math.trunc(this.balance * this.rate / 100);
        this.balance += interest;
        this.withdrawals = 0;
        if (interest > 0) {
            this.note("int" + interest);
        }
    }

    kind(): string {
        return "savings";
    }
}

class AccountList {
    account: Account;
    next: AccountList | null;

    constructor(account: Account, next: AccountList | null) {
        this.account = account;
        this.next = next;
    }
}

class Bank {
    accounts: AccountList | null = null;
    failed = 0;

    open(a: Account): Account {
        this.accounts = new AccountList(a, this.accounts);
        return a;
    }

    transfer(from: Account, to: Account, amount: number): void {
        if (from.withdraw(amount)) {
            to.deposit(amount);
        } else {
            this.failed++;
        }
    }

    monthEnd(): number {
        let total = 0;
        let at = this.accounts;
        while (at !== null) {
            at.account.monthEnd();
            total += at.account.getBalance();
            at = at.next;
        }
        return total;
    }

    report(): void {
        let at = this.accounts;
        while (at !== null) {
            console.log("  " + at.account.summary());
            at = at.next;
        }
    }
}

export function run(): void {
    const bank = new Bank();
    const ann = bank.open(new Checking("ann", 100, 50, 7));
    const nest = bank.open(new Savings("nest", 1000, 2, 2));
    const bob = bank.open(new Checking("bob", 20, 0, 5));
    for (let month = 1; month <= 3; month++) {
        ann.withdraw(60 * month);
        bank.transfer(nest, ann, 40);
        bank.transfer(nest, bob, 25 * month);
        bank.transfer(nest, ann, 10);
        bob.withdraw(30);
        if (month === 2) {
            ann.deposit(200);
        }
        console.log("month " + month + " total " + bank.monthEnd() + ", failed " + bank.failed);
    }
    bank.report();
}
