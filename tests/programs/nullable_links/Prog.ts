class Person {
    name: string;
    manager: Person | null;

    constructor(name: string, manager: Person | null) {
        this.name = name;
        this.manager = manager;
    }

    chain(): string {
        return this.manager === null ? this.name : this.name + " > " + this.manager.chain();
    }

    depth(): number {
        let d = 0;
        let m = this.manager;
        while (m !== null) {
            d++;
            m = m.manager;
        }
        return d;
    }
}

function boss(p: Person): Person {
    let top = p;
    while (top.manager !== null) {
        top = top.manager;
    }
    return top;
}

function commonManager(a: Person, b: Person): Person | null {
    let x: Person | null = a.manager;
    while (x !== null) {
        let y: Person | null = b.manager;
        while (y !== null) {
            if (x === y) {
                return x;
            }
            y = y.manager;
        }
        x = x.manager;
    }
    return null;
}

export function run(): void {
    const ceo = new Person("ceo", null);
    const vp = new Person("vp", ceo);
    const lead = new Person("lead", vp);
    const dev = new Person("dev", lead);
    const ops = new Person("ops", vp);
    const loner = new Person("loner", null);
    console.log(dev.chain() + " (" + dev.depth() + ")");
    console.log(boss(ops).name + " " + boss(loner).name);
    const c = commonManager(dev, ops);
    console.log(c === null ? "none" : c.name);
    const d = commonManager(dev, loner);
    console.log(d === null ? "none" : d.name);
    lead.manager = null;
    console.log(dev.chain() + " " + boss(dev).name);
}
