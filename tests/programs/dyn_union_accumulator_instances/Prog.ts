class Acc {
    total: any;

    constructor(start: any) {
        this.total = start;
    }

    add(x: any): Acc {
        this.total = this.total + x;
        return this;
    }
}

export function run(): void {
    const a = new Acc(0);
    a.add(5).add(7);
    const b = new Acc("");
    b.add("x").add(3).add("y");
    console.log(a.total);
    console.log(b.total);
    console.log(new Acc(a.total).add(b.total).total);
}
