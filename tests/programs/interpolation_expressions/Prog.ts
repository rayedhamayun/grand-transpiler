class Order {
    item: string;
    qty: number;
    price: number;

    constructor(item: string, qty: number, price: number) {
        this.item = item;
        this.qty = qty;
        this.price = price;
    }

    total(): number {
        return this.qty * this.price;
    }
}

function plural(n: number, word: string): string {
    return `${n} ${word}${n === 1 ? "" : "s"}`;
}

export function run(): void {
    const o = new Order("lamp", 3, 20);
    console.log(`${plural(o.qty, o.item)} at ${o.price} = ${o.total()}`);
    console.log(`${plural(1, "box")}, ${plural(0, "box")}, ${plural(2, "cat")}`);
    const tax = Math.trunc(o.total() * 13 / 100);
    console.log(`tax ${tax}, total ${o.total() + tax}${o.total() > 50 ? " (free shipping)" : ""}`);
    let rows = "";
    for (let i = 1; i <= 3; i++) {
        rows = rows + `[${i}:${i * i}]`;
    }
    console.log(`rows ${rows} end`);
}
