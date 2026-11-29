class Inner {
    value = 1;
    name = "in";
}

class Outer {
    inner = new Inner();
    count = 0;
}

export function run(): void {
    const o: any = new Outer();
    o.inner.value = 5;
    o.inner.value += 3;
    o.inner.name = o.inner.name + "ner";
    o.count = o.inner.value * 2;
    console.log(o.inner.value);
    console.log(o.inner.name);
    console.log(o.count);
    const other: any = o.inner;
    other.value = 100;
    console.log(o.inner.value + o.count);
}
