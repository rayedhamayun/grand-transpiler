class Counter {
    count: number = 0;
    step: number;

    constructor(step: number) {
        this.step = step;
    }

    tick(): number {
        this.count += this.step;
        return this.count;
    }
}

let current: any = null;

function tickCurrent(): number {
    if (current === null) {
        current = new Counter(5);
    }
    return current.tick();
}

export function run(): void {
    console.log(tickCurrent());
    console.log(tickCurrent());
    current = null;
    console.log(tickCurrent());
}
