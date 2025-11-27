#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// --- Constants (I'm adding these as a suggestion) ---
#define MAX_STOCK_ITEMS 100
#define MAX_CART_ITEMS 20
#define MAX_ID_LEN 5
#define MAX_NAME_LEN 10

// --- Data Structures ---

// Represents one product in the store's inventory
typedef struct {
    char id[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    int stockQuantity;
    float price;
} Product;

// Represents one item in the user's shopping cart
typedef struct {
    char productID[MAX_ID_LEN];
    int quantity;
} CartItem;

/*
 * Reads the Stock.csv file into the 'stock' array.
 * Skips the first (header) line.
 * Returns the total number of products loaded.
 */
int loadStock(Product stock[]) {
    FILE *file = fopen("Stock.csv", "r");
    if (file == NULL) {
        perror("Error opening file");
        return 0;
    }

    char line[256];
    int count = 0;

    fgets(line, sizeof(line), file); // Skip header line

    while (fgets(line, sizeof(line), file)) {
        if (count >= MAX_STOCK_ITEMS) break; // Use constant

        char *token;
        // 1. Get ID
        token = strtok(line, ",");
        if (token) {
            strncpy(stock[count].id, token, MAX_ID_LEN - 1);
            stock[count].id[MAX_ID_LEN - 1] = '\0';
        }

        // 2. Get Name
        token = strtok(NULL, ",");
        if (token) {
            strncpy(stock[count].name, token, MAX_NAME_LEN - 1);
            stock[count].name[MAX_NAME_LEN - 1] = '\0';
        }

        // 3. Get Stock Quantity
        token = strtok(NULL, ",");
        if (token) stock[count].stockQuantity = atoi(token);

        // 4. Get Price
        token = strtok(NULL, ",");
        if (token) stock[count].price = atof(token);
        
        count++;
    }
    fclose(file);
    return count;
}

/*
 * Prints a formatted list of all products in the store's stock.
 */
void showProductList(Product stock[], int count) {
    printf("\n--- Available Products ---\n");
    printf("ID   | Name                 | Stock     | Price\n");
    printf("--------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%s | %-20s | %d | $%.2f\n", 
               stock[i].id, stock[i].name, stock[i].stockQuantity, stock[i].price);
    }
}

/*
 * Helper function to find a product in the 'stock' array by its ID.
 * Returns a pointer to the Product struct if found, otherwise returns NULL.
 */
Product* findProductById(Product stock[], int productCount, const char* idToFind) {
    for (int i = 0; i < productCount; i++) {
        if (strcmp(stock[i].id, idToFind) == 0) {
            return &stock[i]; 
        }
    }
    return NULL;
}

/*
 * Manages adding items to the cart.
 * Loops until the user types 'END'.
 * Updates the main stock quantity.
 */
void addToCart(Product stock[], int productCount, CartItem cart[], int *cartCount) {
    char id_input[MAX_ID_LEN];
    while (1) {
        printf("\nProduct ID to add (or type 'END' to finish): ");
        scanf("%4s", id_input); // Good, safe use of %4s
        if (strcmp(id_input, "END") == 0) {
            break;
        }

        Product *product = findProductById(stock, productCount, id_input);
        
        // --- Validation Checks ---
        if (product == NULL) {
            printf("Error: Product ID %s not found. Please try again.\n", id_input);
            continue;
        }
        if (product->stockQuantity == 0) {
            printf("Sorry, %s is OUT OF STOCK.\n", product->name);
            continue;
        }
        int quantity;
        printf("  Enter quantity for %s (in stock: %d): ", product->name, product->stockQuantity);
        scanf("%d", &quantity);
        if (quantity <= 0) {
            printf("  Error: Invalid quantity.\n");
            continue;
        }
        if (quantity > product->stockQuantity) {
            printf("  Error: Not enough in stock. Only %d available.\n", product->stockQuantity);
            continue; 
        }
        if (*cartCount >= MAX_CART_ITEMS) { 
            printf("  Error: Cart is full.\n");
            break;
        }

        // --- Add to Cart ---
        product->stockQuantity -= quantity; // Remove from main stock
        strcpy(cart[*cartCount].productID, product->id);
        cart[*cartCount].quantity = quantity;
        (*cartCount)++;
        
        printf("  Added %s (x%d) to cart.\n", product->name, quantity);
    }
    printf("Returning to main menu...\n");
}

/*
 * Calculates the final bill, applies a discount, and saves a receipt.
 * Prints bill to both console and "receipt.txt".
 */
void checkout(CartItem cart[], int cartCount, Product stock[], int productCount) {  
    float subtotal = 0.0;
    float total = 0.0;
    const float DISCOUNT_THRESHOLD = 500.00;
    const float DISCOUNT_RATE = 0.10;

    FILE *receiptFile = fopen("receipt.txt", "w");
    
    if (receiptFile == NULL) {
        perror("Error: Could not create receipt.txt");
    }

    // --- Print to Console and File ---
    printf("\n--- Final Bill ---\n");
    if (receiptFile) fprintf(receiptFile, "--- Final Bill ---\n");

    for (int i = 0; i < cartCount; i++) {
        Product *product = findProductById(stock, productCount, cart[i].productID); 
        if (product) {
            float itemTotal = product->price * cart[i].quantity;
            
            printf("%s (x%d) - $%.2f\n", product->name, cart[i].quantity, itemTotal);
            if (receiptFile) fprintf(receiptFile, "%s (x%d) - $%.2f\n", product->name, cart[i].quantity, itemTotal);
            
            subtotal += itemTotal;
        }
    }
    
    printf("--------------------\n");
    if (receiptFile) fprintf(receiptFile, "--------------------\n");

    printf("Subtotal: $%.2f\n", subtotal);
    if (receiptFile) fprintf(receiptFile, "Subtotal: $%.2f\n", subtotal);

    // --- Discount Logic ---
    if (subtotal >= DISCOUNT_THRESHOLD) {
        float discountAmount = subtotal * DISCOUNT_RATE;
        total = subtotal - discountAmount;
        
        printf("Discount (10%%): -$%.2f\n", discountAmount);
        printf("Total: $%.2f\n", total);
        if (receiptFile) {
            fprintf(receiptFile, "Discount (10%%): -$%.2f\n", discountAmount);
            fprintf(receiptFile, "Total: $%.2f\n", total);
        }
    } else {
        total = subtotal;
        float needed = DISCOUNT_THRESHOLD - subtotal;
        
        printf("Total: $%.2f\n", total);
        printf("(Spend $%.2f more to get a 10%% discount!)\n", needed);
        if (receiptFile) {
            fprintf(receiptFile, "Total: $%.2f\n", total);
            fprintf(receiptFile, "(Spend $%.2f more to get a 10%% discount!)\n", needed);
        }
    }

    // --- Close File ---
    if (receiptFile) {
        fclose(receiptFile);
        printf("\nReceipt successfully saved to receipt.txt\n");
    }
}

/*
 * Helper function to find the index (0, 1, 2...) of an item in the cart.
 * Returns -1 if the item is not found.
 */
static int findCartItemIndex(CartItem cart[], int cartCount, const char* idToFind) {
    for (int i = 0; i < cartCount; i++) {
        if (strcmp(cart[i].productID, idToFind) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Displays all items currently in the user's cart and the subtotal.
 */
void showCart(CartItem cart[], int cartCount, Product stock[], int productCount) {
    if (cartCount == 0) {
        printf("\nYour shopping cart is empty.\n");
        return;
    }
    printf("\n--- Your Shopping Cart ---\n");
    printf("ID    | Name                 | Qty | Price     | Item Total\n");
    printf("-------------------------------------------------------------\n");
    float subtotal = 0.0;
    for (int i = 0; i < cartCount; i++) {
        Product *product = findProductById(stock, productCount, cart[i].productID);
        if (product) {
            float itemTotal = product->price * cart[i].quantity;
            printf("%-5s | %-20s | %3d | $%8.2f | $%8.2f\n",
                   product->id,
                   product->name,
                   cart[i].quantity,
                   product->price,
                   itemTotal);
            subtotal += itemTotal;
        } else {
            printf("%-5s | [Product Not Found] | %3d | $   ?.?? | $   ?.??\n",
                   cart[i].productID, cart[i].quantity);
        }
    }

    printf("-------------------------------------------------------------\n");
    printf("Subtotal: $%.2f\n", subtotal);
}

/*
 * Updates the quantity of an item in the cart.
 * If new quantity is 0, removes the item.
 * Correctly adjusts the main 'stock' quantity.
 */
void updateCartItem(CartItem cart[], int *cartCount, Product stock[], int productCount) {
    if (*cartCount == 0) {
        printf("\nCart is empty. Nothing to update.\n");
        return;
    }
    showCart(cart, *cartCount, stock, productCount);
    
    char id_input[MAX_ID_LEN];
    printf("\nEnter Product ID to update: ");
    scanf("%4s", id_input);
    
    int index = findCartItemIndex(cart, *cartCount, id_input);
    if (index == -1) {
        printf("Error: Product ID %s not found in your cart.\n", id_input);
        return;
    }
    
    Product *product = findProductById(stock, productCount, cart[index].productID);
    if (!product) {
        printf("Error: Could not find product details.\n");
        return;
    }

    int oldQuantity = cart[index].quantity;
    int totalAvailableStock = product->stockQuantity + oldQuantity;
    
    printf("Updating %s. Current quantity: %d\n", product->name, oldQuantity);
    printf("Enter new quantity (Max available: %d) or 0 to remove: ", totalAvailableStock); 
    
    int newQuantity;
    scanf("%d", &newQuantity);
    
    if (newQuantity == 0) {
        // --- Remove Item ---
        printf("Quantity set to 0. Removing %s from cart...\n", product->name);
        product->stockQuantity += oldQuantity; // Return stock
        for (int i = index; i < (*cartCount - 1); i++) {
            cart[i] = cart[i + 1]; // Shift array
        }
        (*cartCount)--;
    } else if (newQuantity < 0) {
        printf("Error: Invalid quantity. Must be 0 or more.\n");
    } else if (newQuantity > totalAvailableStock) {
        printf("Error: Not enough in stock. Only %d total available.\n", totalAvailableStock);
    } else {
        // --- Update Item ---
        int difference = newQuantity - oldQuantity;
        cart[index].quantity = newQuantity;
        product->stockQuantity -= difference; // Adjust stock
        printf("Quantity for %s updated to %d.\n", product->name, newQuantity);
        printf("Stock remaining on shelf: %d\n", product->stockQuantity);
    }
}

/*
 * Removes an item from the cart and returns its quantity to the main stock.
 */
void removeCartItem(CartItem cart[], int *cartCount, Product stock[], int productCount) {
    if (*cartCount == 0) {
        printf("\nCart is empty. Nothing to remove.\n");
        return;
    }
    showCart(cart, *cartCount, stock, productCount);
    
    char id_input[MAX_ID_LEN];
    printf("\nEnter Product ID to remove: ");
    scanf("%4s", id_input);
    
    int index = findCartItemIndex(cart, *cartCount, id_input);
    if (index == -1) {
        printf("Error: Product ID %s not found in your cart.\n", id_input);
        return;
    }
    
    // Find product to return stock
    Product *product = findProductById(stock, productCount, cart[index].productID);
    if (product) {
        product->stockQuantity += cart[index].quantity; // Return stock
    }
    
    // Shift array
    for (int i = index; i < (*cartCount - 1); i++) {
        cart[i] = cart[i + 1];
    }
    (*cartCount)--;
    printf("Item removed from cart.\n");
}

/*
 * Main function: Entry point of the program.
 * Initializes data, loads stock, and runs the main menu loop.
 */
int main() {
    Product storeStock[MAX_STOCK_ITEMS]; // Use constant
    CartItem userCart[MAX_CART_ITEMS];  // Use constant
    
    int productCount = 0;
    int cartCount = 0;
    
    productCount = loadStock(storeStock);
    if (productCount == 0) {
        printf("Could not load stock. Exiting.\n");
        return 1;
    }
    
    printf("Welcome to the C Shop! We have %d products.\n", productCount);
    
    int choice = 0;
    while (choice != 6) {
        // --- Main Menu ---
        printf("\n--- Main Menu ---\n");
        printf("1. Show Product List\n");
        printf("2. Add Item to Cart\n");
        printf("3. Show Cart\n");
        printf("4. Update Cart Item\n");
        printf("5. Remove Item from Cart\n");
        printf("6. Checkout and Exit\n");
        printf("Enter your choice: ");
        
        scanf("%d", &choice);
        
        switch (choice) {
            case 1:
                showProductList(storeStock, productCount);
                break;
            case 2:
                addToCart(storeStock, productCount, userCart, &cartCount);
                break;
            case 3:
                showCart(userCart, cartCount, storeStock, productCount);
                break;
            case 4:
                updateCartItem(userCart, &cartCount, storeStock, productCount);
                break;
            case 5:
                removeCartItem(userCart, &cartCount, storeStock, productCount);
                break;
            case 6:
                checkout(userCart, cartCount, storeStock, productCount);
                printf("Thank you for shopping!\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    }
    return 0;
}