class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

let shared: any = new Counter();

function bump(): number {
    return shared.tick();
}

function peek(): number {
    return shared.count;
}

export function run(): void {
    bump();
    bump();
    console.log(peek());
    shared = new Counter();
    console.log(bump() + peek());
}
