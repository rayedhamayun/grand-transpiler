class Item {
    name: string;
    qty: any;
    price: any;
    note: any = null;
    next: Item | null = null;

    constructor(name: string, qty: any, price: any) {
        this.name = name;
        this.qty = qty;
        this.price = price;
    }
}

class Order {
    name: string;
    amount: any;
    next: Order | null;

    constructor(name: string, amount: any, next: Order | null) {
        this.name = name;
        this.amount = amount;
        this.next = next;
    }
}

class Inventory {
    head: Item | null = null;
    count = 0;

    add(name: string, qty: any, price: any): Item {
        const item = new Item(name, qty, price);
        item.next = this.head;
        this.head = item;
        this.count++;
        return item;
    }

    find(name: string): any {
        let i = this.head;
        while (i !== null) {
            if (i.name === name) {
                return i;
            }
            i = i.next;
        }
        return null;
    }

    sell(name: string, amount: any): any {
        const item = this.find(name);
        if (item === null) {
            return "unknown item " + name;
        }
        if (item.qty < amount) {
            return "only " + item.qty + " " + name + " left";
        }
        item.qty -= amount;
        return amount * item.price;
    }

    restock(name: string, amount: any): void {
        const item = this.find(name);
        if (item !== null) {
            item.qty += amount;
            item.note = "restocked " + amount;
        }
    }

    value(): number {
        let total = 0;
        let i = this.head;
        while (i !== null) {
            total += i.qty * i.price;
            i = i.next;
        }
        return total;
    }

    report(): string {
        let out = "";
        let i = this.head;
        while (i !== null) {
            out = out + i.name + ":" + i.qty + (i.note === null ? "" : " (" + i.note + ")") + "; ";
            i = i.next;
        }
        return out;
    }

    lowStock(limit: any): string {
        let out = "";
        let i = this.head;
        while (i !== null) {
            if (i.qty < limit) {
                out = out + i.name + " ";
            }
            i = i.next;
        }
        return out === "" ? "none" : out;
    }
}

function receipt(r: any): string {
    return typeof r === "number" ? "paid " + r : "error: " + r;
}

export function run(): void {
    const inv = new Inventory();
    inv.add("apple", 10, 3);
    inv.add("pear", 4, 5);
    inv.add("fig", 0, 12);
    console.log(inv.report());
    console.log(receipt(inv.sell("apple", 3)));
    console.log(receipt(inv.sell("pear", 9)));
    console.log(receipt(inv.sell("kiwi", 1)));
    inv.restock("fig", 6);
    console.log(receipt(inv.sell("fig", 2)));
    console.log(inv.report());
    console.log(inv.value() + " " + inv.lowStock(5));
    let orders: Order | null = new Order("apple", 2, new Order("fig", 5, new Order("pear", 4, new Order("plum", 1, new Order("apple", 1, null)))));
    let revenue = 0;
    let failures = 0;
    while (orders !== null) {
        const r = inv.sell(orders.name, orders.amount);
        if (typeof r === "number") {
            revenue += r;
        } else {
            failures++;
            console.log("  " + r);
        }
        orders = orders.next;
    }
    console.log(revenue + " revenue, " + failures + " failed");
    console.log(inv.report() + inv.lowStock(1));
}
