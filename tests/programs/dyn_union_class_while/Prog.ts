class Countdown {
    left: number;

    constructor(left: number) {
        this.left = left;
    }

    next(): any {
        if (this.left == 0) {
            return "liftoff";
        }
        return new Countdown(this.left - 1);
    }
}

export function run(): void {
    let cur: any = new Countdown(3);
    while (cur instanceof Countdown) {
        console.log("t-" + cur.left);
        cur = cur.next();
    }
    console.log(cur);
}
