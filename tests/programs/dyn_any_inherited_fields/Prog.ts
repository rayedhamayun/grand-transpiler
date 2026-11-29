class Account {
    owner: string;
    balance: number;

    constructor(owner: string, balance: number) {
        this.owner = owner;
        this.balance = balance;
    }
}

class Savings extends Account {
    rate: number;

    constructor(owner: string, balance: number, rate: number) {
        super(owner, balance);
        this.rate = rate;
    }
}

function yearly(a: any): string {
    return a.owner + " earns " + (a.balance * a.rate / 100);
}

export function run(): void {
    const s: any = new Savings("ann", 2000, 5);
    console.log(yearly(s));
    s.balance = s.balance + 1000;
    s.rate++;
    console.log(yearly(s));
    console.log(s.owner.length + s.rate);
}
