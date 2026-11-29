class Account {
    id: string;
    balance = 0;
    changes = 0;
    next: Account | null = null;

    constructor(id: string) {
        this.id = id;
    }
}

class Transfer {
    from: Account;
    to: Account;

    constructor(from: Account, to: Account) {
        this.from = from;
        this.to = to;
    }
}

class Txn {
    amount: any;
    memo: any;
    next: Txn | null = null;

    constructor(amount: any, memo: any) {
        this.amount = amount;
        this.memo = memo;
    }
}

class Bank {
    accounts: Account | null = null;
    first: Txn | null = null;
    last: Txn | null = null;
    rejected = 0;

    open(id: string): Account {
        const a = new Account(id);
        a.next = this.accounts;
        this.accounts = a;
        return a;
    }

    find(id: string): Account | null {
        let a = this.accounts;
        while (a !== null) {
            if (a.id === id) {
                return a;
            }
            a = a.next;
        }
        return null;
    }

    record(amount: any, memo: any): Bank {
        const t = new Txn(amount, memo);
        if (this.last === null) {
            this.first = t;
        } else {
            this.last.next = t;
        }
        this.last = t;
        return this;
    }

    apply(t: Txn): string {
        const amount = t.amount;
        const memo = t.memo;
        if (memo === null) {
            let a = this.accounts;
            let paid = 0;
            while (a !== null) {
                const interest = Math.trunc(a.balance * amount / 100);
                a.balance += interest;
                a.changes++;
                paid += interest;
                a = a.next;
            }
            return "interest " + amount + "% paid " + paid;
        }
        if (memo instanceof Transfer) {
            if (memo.from.balance < amount) {
                this.rejected++;
                return "rejected transfer of " + amount + " from " + memo.from.id;
            }
            memo.from.balance -= amount;
            memo.to.balance += amount;
            memo.from.changes++;
            memo.to.changes++;
            return "moved " + amount + " " + memo.from.id + "->" + memo.to.id;
        }
        const a = this.find(memo);
        if (a === null) {
            this.rejected++;
            return "no account " + memo;
        }
        if (a.balance + amount < 0) {
            this.rejected++;
            return "rejected withdrawal of " + -amount + " from " + memo;
        }
        a.balance += amount;
        a.changes++;
        return (amount < 0 ? "withdrew " + -amount : "deposited " + amount) + " " + memo;
    }

    settle(): void {
        let t = this.first;
        while (t !== null) {
            console.log(this.apply(t));
            t = t.next;
        }
        this.first = null;
        this.last = null;
    }

    statement(): string {
        let out = "";
        let a = this.accounts;
        while (a !== null) {
            out = out + a.id + "=" + a.balance + "(" + a.changes + ") ";
            a = a.next;
        }
        return out + "rejected " + this.rejected;
    }
}

export function run(): void {
    const bank = new Bank();
    const ann = bank.open("ann");
    const bob = bank.open("bob");
    bank.open("cy");
    bank.record(500, "ann").record(200, "bob").record(-50, "ann").record(-300, "bob");
    bank.record(150, new Transfer(ann, bob)).record(900, new Transfer(bob, ann)).record(10, null);
    bank.record(25, "dee").record(40, new Transfer(bob, bank.find("cy")!));
    bank.settle();
    console.log(bank.statement());
    bank.record(-1000, "cy").record(5, null);
    bank.settle();
    console.log(bank.statement());
}
