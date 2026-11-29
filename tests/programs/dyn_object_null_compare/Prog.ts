class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

function state(v: any, other: any): string {
    if (v === null) {
        return "missing";
    }
    return v === other ? "matches" : "differs";
}

export function run(): void {
    const a = new Counter();
    const b = new Counter();
    console.log(state(null, a));
    console.log(state(a, a));
    console.log(state(a, b));
}
