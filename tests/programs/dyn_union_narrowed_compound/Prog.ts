class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

function advance(v: any): any {
    if (typeof v === "number") {
        v += 5;
        return v;
    }
    v.tick();
    return v;
}

export function run(): void {
    const n: any = advance(10);
    console.log(typeof n === "number" ? "number " + n : "other");
    const c: any = advance(new Counter());
    console.log(c instanceof Counter ? "counter " + c.count : "other");
}
