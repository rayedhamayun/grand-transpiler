class Point {
    x: number;
    y: number;

    constructor(x: number, y: number) {
        this.x = x;
        this.y = y;
    }

    sum(): number {
        return this.x + this.y;
    }
}

class Registry {
    static last: any = 0;
    static count = 0;

    static record(v: any): void {
        Registry.last = v;
        Registry.count++;
    }

    static show(): string {
        const v = Registry.last;
        if (typeof v === "number") {
            return Registry.count + ": number " + v;
        }
        if (typeof v === "string") {
            return Registry.count + ": string " + v;
        }
        return Registry.count + ": point " + v.sum();
    }
}

export function run(): void {
    console.log(Registry.show());
    Registry.record(5);
    console.log(Registry.show());
    Registry.record("five");
    console.log(Registry.show());
    Registry.record(new Point(2, 3));
    console.log(Registry.show());
}
