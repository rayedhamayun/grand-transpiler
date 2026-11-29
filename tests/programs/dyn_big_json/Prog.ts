class JPair {
    key: string;
    value: any;
    next: any;

    constructor(key: string, value: any, next: any) {
        this.key = key;
        this.value = value;
        this.next = next;
    }
}

class JObject {
    first: any = null;
    size = 0;

    set(key: string, value: any): JObject {
        let p = this.first;
        while (p !== null) {
            if (p.key === key) {
                p.value = value;
                return this;
            }
            p = p.next;
        }
        this.first = new JPair(key, value, this.first);
        this.size++;
        return this;
    }

    get(key: string): any {
        let p = this.first;
        while (p !== null) {
            if (p.key === key) {
                return p.value;
            }
            p = p.next;
        }
        return null;
    }
}

class Cell {
    value: any;
    next: any = null;

    constructor(value: any) {
        this.value = value;
    }
}

class JList {
    head: any = null;
    tail: any = null;
    length = 0;

    push(value: any): JList {
        const cell = new Cell(value);
        if (this.tail === null) {
            this.head = cell;
        } else {
            this.tail.next = cell;
        }
        this.tail = cell;
        this.length++;
        return this;
    }
}

function serialize(v: any): string {
    if (v === null) {
        return "null";
    }
    if (typeof v === "number") {
        return "" + v;
    }
    if (typeof v === "string") {
        return "\"" + v + "\"";
    }
    if (v instanceof JList) {
        let out = "[";
        let c = v.head;
        while (c !== null) {
            out = out + serialize(c.value);
            c = c.next;
            if (c !== null) {
                out = out + ",";
            }
        }
        return out + "]";
    }
    let out = "{";
    let p = v.first;
    while (p !== null) {
        out = out + "\"" + p.key + "\":" + serialize(p.value);
        p = p.next;
        if (p !== null) {
            out = out + ",";
        }
    }
    return out + "}";
}

function sumNumbers(v: any): number {
    if (typeof v === "number") {
        return v;
    }
    let total = 0;
    if (v instanceof JList) {
        let c = v.head;
        while (c !== null) {
            total += sumNumbers(c.value);
            c = c.next;
        }
    } else if (v instanceof JObject) {
        let p = v.first;
        while (p !== null) {
            total += sumNumbers(p.value);
            p = p.next;
        }
    }
    return total;
}

function depth(v: any): number {
    let best = 0;
    if (v instanceof JList) {
        let c = v.head;
        while (c !== null) {
            const d = depth(c.value);
            if (d > best) {
                best = d;
            }
            c = c.next;
        }
        return best + 1;
    }
    if (v instanceof JObject) {
        let p = v.first;
        while (p !== null) {
            const d = depth(p.value);
            if (d > best) {
                best = d;
            }
            p = p.next;
        }
        return best + 1;
    }
    return 0;
}

export function run(): void {
    const scores = new JList().push(90).push(72).push(85);
    const user = new JObject().set("name", "ada").set("age", 36).set("scores", scores);
    const doc = new JObject().set("version", 2).set("user", user).set("tags", new JList().push("x").push("y")).set("extra", null);
    console.log(serialize(doc));
    console.log(sumNumbers(doc) + " " + depth(doc));
    user.set("age", 37);
    scores.push(100);
    console.log(serialize(doc.get("user")));
    console.log(sumNumbers(doc.get("user")) + " " + (user.get("scores") as JList).length);
    const missing = doc.get("nope");
    console.log(missing === null ? "missing" : "found");
    console.log(serialize(doc.get("tags")) + " " + doc.size + " " + user.size);
}
