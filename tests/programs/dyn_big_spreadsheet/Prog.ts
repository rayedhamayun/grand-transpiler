class SumOf {
    a: string;
    b: string;

    constructor(a: string, b: string) {
        this.a = a;
        this.b = b;
    }
}

class Product {
    a: string;
    b: string;

    constructor(a: string, b: string) {
        this.a = a;
        this.b = b;
    }
}

class Join {
    a: string;
    b: string;
    sep: string;

    constructor(a: string, b: string, sep: string) {
        this.a = a;
        this.b = b;
        this.sep = sep;
    }
}

class Cell {
    name: string;
    content: any;
    next: Cell | null;

    constructor(name: string, content: any, next: Cell | null) {
        this.name = name;
        this.content = content;
        this.next = next;
    }
}

class Sheet {
    first: Cell | null = null;
    evaluations = 0;

    find(name: string): Cell | null {
        let c = this.first;
        while (c !== null) {
            if (c.name === name) {
                return c;
            }
            c = c.next;
        }
        return null;
    }

    set(name: string, content: any): void {
        const c = this.find(name);
        if (c !== null) {
            c.content = content;
        } else {
            this.first = new Cell(name, content, this.first);
        }
    }

    value(name: string): any {
        const c = this.find(name);
        if (c === null) {
            return 0;
        }
        this.evaluations++;
        const v = c.content;
        if (v instanceof SumOf) {
            return this.value(v.a) + this.value(v.b);
        }
        if (v instanceof Product) {
            return this.value(v.a) * this.value(v.b);
        }
        if (v instanceof Join) {
            return "" + this.value(v.a) + v.sep + this.value(v.b);
        }
        return v;
    }

    show(name: string): string {
        const v = this.value(name);
        return name + "=" + (typeof v === "number" ? "#" + v : "'" + v + "'");
    }

    formulas(): number {
        let n = 0;
        let c = this.first;
        while (c !== null) {
            const v = c.content;
            if (v instanceof SumOf || v instanceof Product || v instanceof Join) {
                n++;
            }
            c = c.next;
        }
        return n;
    }
}

export function run(): void {
    const s = new Sheet();
    s.set("a", 4);
    s.set("b", 5);
    s.set("c", new SumOf("a", "b"));
    s.set("d", new Product("c", "c"));
    s.set("title", "total");
    s.set("e", new Join("title", "d", ": "));
    s.set("f", new SumOf("title", "a"));
    console.log(s.show("a") + " " + s.show("b") + " " + s.show("c"));
    console.log(s.show("d") + " " + s.show("e") + " " + s.show("f"));
    console.log(s.show("missing") + " " + s.formulas() + " " + s.evaluations);
    s.set("a", 10);
    console.log(s.show("c") + " " + s.show("d") + " " + s.show("e"));
    s.set("b", "x");
    s.set("d", 7);
    console.log(s.show("c") + " " + s.show("e") + " " + s.formulas());
}
