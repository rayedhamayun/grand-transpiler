class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

let state: any = null;

function report(): string {
    if (state === null) {
        return "unset";
    }
    if (state instanceof Counter) {
        return "count " + state.tick();
    }
    return "label " + state;
}

export function run(): void {
    console.log(report());
    state = "ready";
    console.log(report());
    state = new Counter();
    console.log(report());
    console.log(report());
}
