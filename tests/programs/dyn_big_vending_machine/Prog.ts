class Refund {
    reason: string;

    constructor(reason: string) {
        this.reason = reason;
    }
}

class Product {
    name: string;
    price: number;
    count: number;
    next: Product | null;

    constructor(name: string, price: number, count: number, next: Product | null) {
        this.name = name;
        this.price = price;
        this.count = count;
        this.next = next;
    }
}

class Machine {
    credit = 0;
    sales = 0;
    products: Product | null = null;

    stock(name: string, price: number, count: number): void {
        this.products = new Product(name, price, count, this.products);
    }

    slot(name: string): Product | null {
        let p = this.products;
        while (p !== null) {
            if (p.name === name) {
                return p;
            }
            p = p.next;
        }
        return null;
    }

    insert(input: any): string {
        if (typeof input === "number") {
            if (input !== 5 && input !== 10 && input !== 25) {
                return "rejected coin " + input;
            }
            this.credit += input;
            return "credit " + this.credit;
        }
        if (input instanceof Refund) {
            const back = this.credit;
            this.credit = 0;
            return "refund " + back + " (" + input.reason + ")";
        }
        if (input === "cancel") {
            return this.insert(new Refund("cancelled"));
        }
        const p = this.slot(input);
        if (p === null) {
            return "no product " + input;
        }
        if (p.count === 0) {
            return input + " sold out";
        }
        if (this.credit < p.price) {
            return "need " + (p.price - this.credit) + " more for " + input;
        }
        this.credit -= p.price;
        p.count--;
        this.sales++;
        return "vend " + input + ", change " + this.credit;
    }
}

function input(i: number): any {
    if (i === 0 || i === 1 || i === 7) {
        return 25;
    }
    if (i === 2 || i === 13) {
        return "cola";
    }
    if (i === 3) {
        return 3;
    }
    if (i === 4 || i === 11) {
        return 10;
    }
    if (i === 5 || i === 8) {
        return "chips";
    }
    if (i === 6) {
        return "gum";
    }
    if (i === 9) {
        return 5;
    }
    if (i === 10) {
        return "cancel";
    }
    if (i === 12) {
        return new Refund("door opened");
    }
    return "water";
}

function describe(v: any): string {
    if (typeof v === "number") {
        return "coin " + v;
    }
    if (typeof v === "string") {
        return "press " + v;
    }
    return "refund request";
}

export function run(): void {
    const m = new Machine();
    m.stock("gum", 15, 0);
    m.stock("chips", 35, 2);
    m.stock("cola", 50, 1);
    for (let i = 0; i < 15; i++) {
        const v = input(i);
        console.log(describe(v) + " -> " + m.insert(v));
    }
    console.log(m.sales + " sales, credit " + m.credit);
}
