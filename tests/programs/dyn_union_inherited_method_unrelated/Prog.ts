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

class Robot {
    describe(): string {
        return "beep";
    }
}

function talk(v: any): string {
    return v.describe();
}

export function run(): void {
    let v: any = new Dog("rex");
    console.log(talk(v));
    v = new Robot();
    console.log(talk(v));
    v = new Cat("kit");
    console.log(talk(v));
}
