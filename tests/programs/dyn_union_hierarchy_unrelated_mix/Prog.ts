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

class Robot {
    label: string = "unit";

    describe(): string {
        return "robot beeps";
    }
}

function speak(v: any): string {
    return v.describe();
}

export function run(): void {
    console.log(speak(new Dog()));
    console.log(speak(new Cat()));
    console.log(speak(new Robot()));
}
