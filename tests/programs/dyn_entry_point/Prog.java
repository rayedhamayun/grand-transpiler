public class Prog {
    static String greeting = "hi";
    static int times = 2;

    public static void main(String[] args) {
        for (int i = 0; i < times; i++) {
            greeting = greeting + "!";
        }
        System.out.println(greeting);
    }
}
