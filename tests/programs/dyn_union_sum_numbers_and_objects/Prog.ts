class Box {
    value: any;
    next: Box | null;

    constructor(value: any, next: Box | null) {
        this.value = value;
        this.next = next;
    }
}

class Coin {
    cents: number;

    constructor(cents: number) {
        this.cents = cents;
    }

    value(): number {
        return this.cents;
    }
}

class Bill {
    dollars: number;

    constructor(dollars: number) {
        this.dollars = dollars;
    }

    value(): number {
        return this.dollars * 100;
    }
}

function worth(v: any): number {
    return typeof v === "number" ? v : v.value();
}

export function run(): void {
    let wallet: Box | null = new Box(25, new Box(new Coin(10), new Box(new Bill(5), new Box(3, null))));
    let total = 0;
    while (wallet !== null) {
        total += worth(wallet.value);
        wallet = wallet.next;
    }
    console.log(total);
    console.log(worth(new Bill(2)) - worth(new Coin(1)) - worth(4));
}
