class Handler {
    take(v: any): string {
        return "base " + v;
    }
}

class Doubler extends Handler {
    take(v: any): string {
        if (typeof v === "number") {
            return "double " + (v * 2);
        }
        return super.take(v);
    }
}

function feed(h: Handler, v: any): void {
    console.log(h.take(v));
}

export function run(): void {
    const plain = new Handler();
    const twice = new Doubler();
    feed(plain, 4);
    feed(plain, "four");
    feed(twice, 4);
    feed(twice, "four");
}
