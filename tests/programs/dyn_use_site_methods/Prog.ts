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

export function report(counter: any): string {
    return "at " + counter.count + " stepping " + counter.step;
}

export function run(): void {
    console.log("report is only called by other code");
}
