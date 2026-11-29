abstract class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }

    abstract sound(): string;

    describe(): string {
        return this.name + " says " + this.sound();
    }
}

class Dog extends Animal {
    constructor(name: string) {
        super(name);
    }

    sound(): string {
        return "woof";
    }

    fetch(): string {
        return this.name + " fetches";
    }
}

class Cat extends Animal {
    lives = 9;

    constructor(name: string) {
        super(name);
    }

    sound(): string {
        return "meow";
    }
}

abstract class Vehicle {
    abstract wheels(): number;
}

class Car extends Vehicle {
    wheels(): number {
        return 4;
    }
}

class Bike extends Vehicle {
    wheels(): number {
        return 2;
    }
}

function describe(v: any): string {
    if (v instanceof Animal) {
        return v.describe();
    }
    if (v instanceof Vehicle) {
        return "vehicle with " + v.wheels() + " wheels";
    }
    return "count " + (v + 1);
}

export function run(): void {
    let v: any = new Dog("rex");
    console.log(describe(v));
    v = new Car();
    console.log(describe(v));
    v = 41;
    console.log(describe(v));
    v = new Cat("tom");
    console.log(describe(v));
    v = new Bike();
    console.log(describe(v));
}
