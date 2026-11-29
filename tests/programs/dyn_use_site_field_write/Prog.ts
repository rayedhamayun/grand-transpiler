class Account {
    balance: number = 0;
    owner: string = "";
}

export function open(account: any, who: any): void {
    account.owner = who;
    account.balance = 100;
}

export function run(): void {
    const a = new Account();
    a.owner = "kim";
    console.log(a.owner + " " + a.balance);
}
