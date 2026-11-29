class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }

    sound(): string {
        return "...";
    }

    describe(): string {
        return this.name + " says " + this.sound();
    }
}

class Dog extends Animal {
    constructor() {
        super("dog");
    }

    override sound(): string {
        return "woof";
    }

    fetch(): string {
        return "fetched";
    }
}

class Cat extends Animal {
    constructor() {
        super("cat");
    }

    override sound(): string {
        return "meow";
    }

    purr(): string {
        return "purr";
    }
}

function react(v: any): string {
    if (v instanceof Dog) {
        return v.describe() + " and " + v.fetch();
    }
    if (v instanceof Animal) {
        return v.describe();
    }
    return "number " + v;
}

export function run(): void {
    console.log(react(new Dog()));
    console.log(react(new Cat()));
    console.log(react(7));
}
