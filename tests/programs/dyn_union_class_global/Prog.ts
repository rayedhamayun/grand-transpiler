class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

let current: any = "idle";

function step(): string {
    if (current instanceof Counter) {
        return "ticked " + current.tick();
    }
    current = current + "!";
    return "text " + current;
}

export function run(): void {
    console.log(step());
    current = new Counter();
    console.log(step());
    console.log(step());
}
