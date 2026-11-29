class Coupon {
    percent: number;
    minimum: number;

    constructor(percent: number, minimum: number) {
        this.percent = percent;
        this.minimum = minimum;
    }
}

class Line {
    product: string;
    price: number;
    qty: number;
    next: Line | null;

    constructor(product: string, price: number, qty: number, next: Line | null) {
        this.product = product;
        this.price = price;
        this.qty = qty;
        this.next = next;
    }
}

class Cart {
    first: Line | null = null;
    items = 0;

    add(product: string, price: number, qty: number): Cart {
        let line = this.first;
        while (line !== null) {
            if (line.product === product) {
                line.qty += qty;
                this.items += qty;
                return this;
            }
            line = line.next;
        }
        this.first = new Line(product, price, qty, this.first);
        this.items += qty;
        return this;
    }

    subtotal(): number {
        let total = 0;
        let line = this.first;
        while (line !== null) {
            total += line.price * line.qty;
            line = line.next;
        }
        return total;
    }

    discountFor(d: any): number {
        const sub = this.subtotal();
        if (d === null) {
            return 0;
        }
        if (typeof d === "number") {
            return d > sub ? sub : d;
        }
        if (typeof d === "string") {
            if (d === "HALF") {
                return Math.trunc(sub / 2);
            }
            if (d === "TENOFF") {
                return 10;
            }
            return 0;
        }
        return sub >= d.minimum ? Math.trunc(sub * d.percent / 100) : 0;
    }

    total(d: any): number {
        const t = this.subtotal() - this.discountFor(d);
        return t + Math.trunc(t * 13 / 100);
    }
}

function describe(d: any): string {
    if (d === null) {
        return "no discount";
    }
    if (typeof d === "number") {
        return d + " off";
    }
    if (typeof d === "string") {
        return "code " + d;
    }
    return d.percent + "% over " + d.minimum;
}

function pick(i: number): any {
    if (i === 1) {
        return 15;
    }
    if (i === 2) {
        return "HALF";
    }
    if (i === 3) {
        return "TENOFF";
    }
    if (i === 4) {
        return "BOGUS";
    }
    if (i === 5) {
        return new Coupon(20, 50);
    }
    if (i === 6) {
        return new Coupon(50, 1000);
    }
    if (i === 7) {
        return 999;
    }
    return null;
}

export function run(): void {
    const cart = new Cart();
    cart.add("pen", 3, 4).add("book", 25, 2).add("pen", 3, 1).add("bag", 40, 1);
    console.log(cart.items + " items, subtotal " + cart.subtotal());
    for (let i = 0; i < 8; i++) {
        const d = pick(i);
        console.log(describe(d) + " -> " + cart.total(d));
    }
    const small = new Cart().add("gum", 1, 3);
    console.log(describe(pick(5)) + " on gum -> " + small.total(pick(5)) + ", " + small.total(pick(7)));
}
